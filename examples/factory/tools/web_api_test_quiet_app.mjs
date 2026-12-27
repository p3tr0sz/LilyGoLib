// The part of web_api_test.mjs about an app that pauses services while it is open (simulator only). The apps of today
// pause scans at most (web_api_test_wifi_apps.mjs), so the sample app takes the place of others: POST /api/_dev/pauses opens it a moment after the answer, like a tap, and
// closes it again. While the web desktop is off the network the test learns what happened from the log afterwards.
import { closeMessage } from './web_api_test_memory.mjs';
import { FILE_BYTES, PIECE, openRequest, readSteadily } from './web_api_test_server_stop.mjs';

const ALL = ['background_scans', 'audio', 'web_desktop', 'wifi'];
const DESKTOP_PAUSED = "web desktop: paused for 'Sample' (the open app)", DESKTOP_BACK = "web desktop: back after 'Sample'";
const WIFI_PAUSED = "wifi: paused for 'Sample' (the open app)", WIFI_BACK = "wifi: back after 'Sample'";
const pause = (ms) => new Promise((done) => setTimeout(done, ms));

export async function testQuietApp({ base, cookie, call, check, waitFor, folder }) {
  console.log('an app that pauses services');
  const state = async () => { try { return (await call('GET', '/api/_dev/resources')).json; } catch { return null; } };
  const logSince = async (from) => { try { return (await call('GET', `/api/logs?after=${from}`)).json.lines.map((line) => line.text); } catch { return []; } };
  const watch = {
    call, check, state, until: waitFor,
    big: `${folder}/big.bin`, tune: `${folder}/tune.wav`,
    open: (method, path, headers = {}, onAnswer = () => {}) => openRequest(base, method, path, { ...headers, cookie }, onAnswer),
    seat: () => takeSeat(base, cookie),
    // Opens and closes it; `ended` gives the lines of the log from there to its end.
    start: async (services, more = {}) => {
      const from = (await call('GET', '/api/logs')).json.next;
      const answer = await call('POST', '/api/_dev/pauses', { services, open_ms: 300, ...more });
      const isOver = (lines) => lines.some((line) => line.startsWith("close 'Sample'") || line.startsWith("refused 'Sample'"));
      return { status: answer.status, ended: () => waitFor(() => logSince(from), isOver, 8000) };
    },
    isOpen: () => waitFor(state, (s) => s?.held.length > 0),
    play: () => call('POST', '/api/audio/play', { path: watch.tune }),
    scan: () => call('POST', '/api/wifi/scan', {}),
    isPlaying: async () => (await call('GET', '/api/audio')).json?.playing === true,
  };
  watch.run = async (services, more) => (await watch.start(services, more)).ended();

  await call('PUT', contentOf(watch.big), Buffer.alloc(FILE_BYTES, 'x'), { raw: true });
  await call('PUT', contentOf(watch.tune), silence(5), { raw: true });
  await testLists(watch);
  await testScansAndAudio(watch);
  await testWifiScan(watch);
  await testBluetoothScan(watch);
  await testScansWhileItOpens(watch);
  await testDeauthFloodScan(watch);
  await testWardriveScan(watch);
  await testDesktopDuringDownload(watch);
  await testWifi(watch);
  await testEverythingWithBluetooth(watch);
  await testRequestThatDoesNotEnd(watch);
  await testServerThatDoesNotStop(watch);
  await testFirmwareUpdate(watch);
  await testToolWithTheRadio(watch);
  await testRefusalHalfWay(watch);
  await call('DELETE', `/api/files?path=${encodeURIComponent(folder)}&recursive=1`);
}

const contentOf = (path) => `/api/files/content?path=${encodeURIComponent(path)}`;

// 16 kHz, 16 bit, mono.
function silence(seconds) {
  const bytes = seconds * 32000, wav = Buffer.alloc(44 + bytes);
  wav.write('RIFF', 0); wav.writeUInt32LE(36 + bytes, 4); wav.write('WAVEfmt ', 8); wav.writeUInt32LE(16, 16);
  wav.writeUInt16LE(1, 20); wav.writeUInt16LE(1, 22); wav.writeUInt32LE(16000, 24); wav.writeUInt32LE(32000, 28);
  wav.writeUInt16LE(2, 32); wav.writeUInt16LE(16, 34); wav.write('data', 36); wav.writeUInt32LE(bytes, 40);
  return wav;
}

// The event socket of a desktop: what it was told, and whether it was closed.
async function takeSeat(base, cookie) {
  const seat = { told: [], isClosed: false };
  const socket = new WebSocket(`${base.replace(/^http/, 'ws')}/api/events`, { headers: { cookie } });
  socket.onmessage = (message) => seat.told.push(JSON.parse(message.data));
  socket.onclose = () => { seat.isClosed = true; };
  await new Promise((done) => { socket.onopen = done; socket.onerror = done; });
  seat.leave = () => socket.close();
  seat.heard = (topic) => seat.told.find((message) => message.t === topic)?.d;
  return seat;
}

const areInOrder = (lines, ...wanted) => wanted.every((line, i) => lines.includes(line) && (!i || lines.indexOf(wanted[i - 1]) < lines.indexOf(line)));
const linkOf = (s) => s?.gates?.['Web desktop link'];
// The desktop may still listen with the LoRa radio, which no app here touches.
const isAllBack = (s) => s?.paused.length === 0 && s.held.length === 0 && ['Bluetooth', 'Microphone', 'Speaker'].every((part) => s.holders[part] === 0) &&
  Object.values(s.gates).every((gate) => gate.running && gate.hushes === 0);
const isRefused = (r) => r.status === 503 && r.json?.error === 'busy';
const CLOSE_IT = 'Close Sample on the watch to use it here';
const isRefusedByName = (r) => isRefused(r) && r.json.app === 'Sample' && r.json.message === CLOSE_IT;

async function testLists({ call, check, state }) {
  check('no app pauses what it uses itself', (await state()).list_problems?.length === 0, (await state()).list_problems);
  const unknown = await call('POST', '/api/_dev/pauses', { services: ['nfc'], open_ms: 300 });
  check('the hook knows the four services only', unknown.status === 400, unknown.json);
}

async function testScansAndAudio({ call, check, state, start, isOpen, isPlaying, play, scan }) {
  await play();
  const wasPlaying = await isPlaying();
  const app = await start(['audio', 'background_scans'], { open_ms: 1500 });
  const open = await isOpen();
  check('an app that pauses scans and audio: the music ends, and the desktop stays connected',
    wasPlaying && open?.paused.join() === 'background_scans,audio' && !(await isPlaying()) && linkOf(open).running, { wasPlaying, open });
  const refused = [await scan(), await play()];
  check('...the desktop neither scans nor plays', refused.every(isRefused), refused.map((r) => r.json));
  await app.ended();
  const again = [await scan(), await play()];
  check('...and does both again after it closed', again[0].status === 202 && again[1].status === 200, again.map((r) => r.json));
  await call('POST', '/api/audio/stop', {});
  check('...with nothing left paused', isAllBack(await state()), await state());
}

async function testWifiScan({ call, check, until, start, isOpen, scan }) {
  const result = async () => (await call('GET', '/api/wifi/scan')).json;
  const end = () => until(result, (r) => r.scanning === false, 5000);
  await end();
  await scan();
  const before = await end();
  await scan();
  const app = await start(['background_scans'], { open_ms: 1000 });
  await isOpen();
  const during = await result();
  check('a Wi-Fi scan that ends for an app that pauses scans says so, and the result before it stays',
    before.outcome === 'complete' && before.networks.length > 0 && during.scanning === false && during.outcome === 'stopped' &&
    during.ts === before.ts && during.networks.length === before.networks.length, { before: before.outcome, during });
  await app.ended();
}

async function testBluetoothScan({ call, check, until, start, isOpen, state }) {
  const scan = (seconds) => call('POST', '/api/ble/scan', { seconds });
  const result = async () => (await call('GET', '/api/ble/scan')).json;
  const end = () => until(result, (r) => r.scanning === false, 5000);
  await scan(1);
  const before = await end();
  const long = await scan(15);
  const app = await start(['background_scans'], { open_ms: 1000 });
  const open = await isOpen();
  const during = await result();
  check('an app that pauses scans opens during a Bluetooth scan of 15 s, which ends',
    long.status === 202 && open?.paused.join() === 'background_scans' && during.scanning === false && open.holders.Bluetooth === 0, { open, during });
  check('...the result before it stays, and the answer says that an app ended the scan', before.outcome === 'complete' && during.outcome === 'stopped' && before.devices.length > 0 && during.ts === before.ts && during.devices.length === before.devices.length, during);
  const refused = await scan(1);
  check('...the desktop starts no new one', isRefused(refused), refused.json);
  await app.ended();
  const again = await scan(1);
  const after = await end();
  check('...and scans again after the app closed', again.status === 202 && after.ts > before.ts && after.devices.length > 0, after);
  check('...with nothing left paused', isAllBack(await until(state, isAllBack, 2000)), await state());
}

// The app waits a moment for the running scan. It is not open yet then, and has its name already.
async function testScansWhileItOpens({ check, start, scan }) {
  await scan();
  const app = await start(['background_scans'], { open_ms: 500 });
  const answers = [];
  let isOver = false;
  const ended = app.ended().then(() => { isOver = true; });
  while (!isOver) answers.push(await scan());
  await ended;
  const refused = answers.filter((r) => r.status !== 202);
  check('every scan that is refused from the moment the app starts to open names it',
    refused.length > 0 && refused.every(isRefusedByName), refused.find((r) => !isRefusedByName(r))?.json ?? answers.length);
}

async function testDeauthFloodScan({ call, check, until, start, isOpen }) {
  const scan = () => call('POST', '/api/deauthflood/scan', {});
  const targets = async () => (await call('GET', '/api/deauthflood/targets')).json;
  const end = () => until(targets, (t) => t?.scanning === false, 5000);
  await scan();
  const before = await end();
  await scan();
  const app = await start(['background_scans'], { open_ms: 1000 });
  await isOpen();
  const during = await end();
  check('the target scan of Deauth Flood ends for the app: it names the app and keeps the last targets',
    during.error === CLOSE_IT && before.targets.length > 0 && during.targets.length === before.targets.length, during);
  const refused = await scan();
  check('...it starts no new one', isRefusedByName(refused), refused.json);
  await app.ended();
  const again = await scan(), after = await end();
  check('...and scans again after the app closed', again.status === 202 && after.error === null && after.targets.length > 0, after);
}

async function testWardriveScan({ call, check, until, start, isOpen }) {
  const scan = () => call('POST', '/api/wardrive/scan', {});
  const session = async () => (await call('GET', '/api/wardrive')).json;
  const end = () => until(session, (s) => s?.scanning === false, 5000);
  const timesSeen = (s) => s.networks.map((network) => network.count).join();
  await call('POST', '/api/wardrive/start', {});
  await scan();
  const before = await end();
  await pause(1100);                                // the time of a scan has whole seconds
  await scan();
  const app = await start(['background_scans'], { open_ms: 1000 });
  await isOpen();
  const during = await end();
  const lines = await app.ended();
  check('a Wardrive scan that ends for the app does not count: the session goes on and its last scan stays',
    before.count > 0 && during.running && during.ts === before.ts && timesSeen(during) === timesSeen(before) &&
      lines.includes('[web] wardrive scan ended early') && !lines.some((line) => line.includes('wardrive scan: 0 seen')), { before, during, lines });
  await scan();
  const after = await end();
  check('...and logs again after the app closed', after.ts > before.ts && after.networks[0].count === before.networks[0].count + 1, after);
  await call('POST', '/api/wardrive/stop', {});
  await call('POST', '/api/wardrive/clear', {});
}

async function testDesktopDuringDownload({ check, open, seat, start, state, big }) {
  const desk = await seat();
  const get = open('GET', contentOf(big), {}, readSteadily);
  get.end();
  await pause(100);
  const app = await start(['web_desktop'], { open_ms: 1000 });
  await pause(700);
  const during = await state();
  const lines = await app.ended();
  check('an app that pauses the web desktop takes it off the network, also during a download', app.status === 200 && during === null, during);
  check('...the desktop was told first: system.desktop.pausing {app}',
    desk.heard('system.desktop.pausing')?.app === 'Sample' && !desk.heard('system.wifi.pausing') && desk.isClosed, desk);
  check('...the download ends early', (await get.ended).status === 'cut');
  check('...the server stops for the app and comes back after it, and Wi-Fi stays on',
    areInOrder(lines, '[web] network link down', DESKTOP_PAUSED, '[web] network link up', DESKTOP_BACK) && !lines.includes(WIFI_PAUSED), lines);
  check('...with nothing left paused, and the browser still paired', isAllBack(await state()), await state());
}

// The simulator's link stays up during this pause, so the test can look.
async function testWifi({ check, seat, start, isOpen, state }) {
  const desk = await seat();
  const app = await start(['wifi'], { open_ms: 1000 });
  const open = await isOpen();
  const lines = await app.ended();
  desk.leave();
  check('an app that pauses Wi-Fi pauses the web desktop too',
    open?.gates['Wi-Fi'].running === false && open.gates['Wi-Fi'].hushes === 1 && linkOf(open).running === false, open?.gates);
  const told = desk.heard('system.wifi.pausing');
  check('...the desktop was told: system.wifi.pausing {by, app}', told?.by === 'the open app' && told.app === 'Sample', desk.told);
  check('...and both are back after it', areInOrder(lines, WIFI_PAUSED, WIFI_BACK) && isAllBack(await state()), lines);
}

async function testEverythingWithBluetooth({ check, run, state }) {
  const lines = await run(ALL, { bluetooth: true });
  check('a Bluetooth app that pauses everything: the desktop goes before Wi-Fi and comes back after it',
    areInOrder(lines, '[web] network link down', DESKTOP_PAUSED, WIFI_PAUSED, 'ble: started (simulator)',
      'ble: stopped (simulator)', WIFI_BACK, '[web] network link up', DESKTOP_BACK), lines);
  check('...with nothing left paused', isAllBack(await state()), await state());
}

async function testRequestThatDoesNotEnd(watch) {
  const { check, open, run, state, scan } = watch;
  const body = JSON.stringify({ ms: 2500 });
  const slow = open('POST', '/api/_dev/slow', { 'content-type': 'application/json', 'content-length': body.length });
  slow.write(body);
  slow.end();
  await pause(100);
  const lines = await run(['background_scans', 'web_desktop']);
  check('a request that does not end: the app is refused, and says why',
    lines.includes("refused 'Sample': The web desktop is busy. Try again.") && !lines.includes(DESKTOP_PAUSED), lines);
  check('...what was paused before is back', isAllBack(await state()) && (await scan()).status === 202, await state());
  await closeMessage(watch);
  await slow.ended;
  await pause(2500);
  const again = await run(['background_scans', 'web_desktop']);
  check('...its late end changes nothing: the next time the app opens', areInOrder(again, DESKTOP_PAUSED, DESKTOP_BACK) && isAllBack(await state()), again);
}

// Scans and music were paused before it, Wi-Fi would come after it.
async function testServerThatDoesNotStop(watch) {
  const { call, check, run, seat, state, scan, play } = watch;
  const desk = await seat();
  await call('POST', '/api/_dev/refuse', { resource: 'Web server' });
  const lines = await run(ALL, { bluetooth: true });
  check('a server that does not stop: the app is refused before Wi-Fi goes, and says why',
    lines.includes("refused 'Sample': The web desktop does not stop. Try again.") && !lines.includes('[web] network link down') &&
      !lines.includes(DESKTOP_PAUSED) && !lines.includes(WIFI_PAUSED) && !lines.includes('ble: started (simulator)'), lines);
  check('...what was paused before is back', isAllBack(await state()), await state());
  const again = [await scan(), await play()];
  check('...so the desktop scans and plays', again[0].status === 202 && again[1].status === 200, again.map((r) => r.json));
  await call('POST', '/api/audio/stop', {});
  check('...it lost its connection and can connect again', desk.isClosed && (await seat()).leave() === undefined);
  await closeMessage(watch);
  const next = await run(ALL, { bluetooth: true });
  check('...the next time the app opens', areInOrder(next, DESKTOP_PAUSED, WIFI_PAUSED, WIFI_BACK, DESKTOP_BACK) && isAllBack(await state()), next);
}

async function testFirmwareUpdate(watch) {
  const { call, check, open, run, play, isPlaying, seat, state } = watch;
  const desk = await seat();
  await play();
  const update = open('POST', '/api/ota/upload', { 'content-length': 2 * PIECE });
  update.write(Buffer.concat([Buffer.from([0xE9]), Buffer.alloc(PIECE - 1)]));
  await pause(200);
  const lines = await run(['audio', 'web_desktop']);
  check('a firmware update that is being written: the app is refused, and says why',
    lines.includes("refused 'Sample': A firmware update is being written. Try again when it is done."), lines);
  check('...before anything stopped: the music plays on and the desktop was told nothing',
    await isPlaying() && !desk.isClosed && !desk.heard('system.desktop.pausing'), desk);
  await closeMessage(watch);
  update.write(Buffer.alloc(PIECE));
  update.end();
  check('...and it is written to its end', (await update.ended).status === 200);
  await call('POST', '/api/audio/stop', {});
  desk.leave();
  check('...with nothing left paused', isAllBack(await state()), await state());
}

async function testToolWithTheRadio(watch) {
  const { call, check, run, state } = watch;
  const sniffer = await call('POST', '/api/sniffer/start', { channel: 1 });
  for (const services of [ALL, ['web_desktop']]) {
    const lines = await run(services);
    check(`a Wi-Fi tool that holds the radio: an app that pauses ${services.join(', ')} is refused before the desktop goes`,
      sniffer.status === 200 && lines.includes("refused 'Sample': Stop Wi-Fi Sniffer first.") && !lines.includes(DESKTOP_PAUSED), lines);
    await closeMessage(watch);
  }
  await call('POST', '/api/sniffer/stop', {});
  check('...with nothing left paused', isAllBack(await state()), await state());
}

async function testRefusalHalfWay(watch) {
  const { call, check, run, state, scan } = watch;
  await call('POST', '/api/_dev/refuse', { resource: 'Speaker' });
  const lines = await run(ALL);
  check('a pause that is refused half way: the app does not open, and what was paused before is back',
    lines.includes("refused 'Sample': Speaker refused (simulator test).") && isAllBack(await state()) && (await scan()).status === 202, lines);
  await closeMessage(watch);
}
