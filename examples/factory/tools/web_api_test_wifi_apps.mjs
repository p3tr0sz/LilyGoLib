// The part of web_api_test.mjs about WiFi and WiFi Analyzer, which pause the background scans while they are open, and
// Wardrive, which must not: its own scan is one of them (simulator only).
import { closeMessage } from './web_api_test_memory.mjs';

const pause = (ms) => new Promise((done) => setTimeout(done, ms));
const SENTINEL_EVERY_MS = 10000;

export async function testWifiApps({ call, check, waitFor, closeApp }) {
  console.log('Wi-Fi apps and the background scans');
  const get = async (path) => (await call('GET', path)).json;
  const watch = {
    call, check, closeApp, until: waitFor,
    state: () => get('/api/_dev/resources'),
    launch: async (name) => (await call('POST', '/api/_dev/launch', { name })).json,
    scan: () => call('POST', '/api/wifi/scan', {}),
    scanEnded: () => waitFor(() => get('/api/wifi/scan'), (s) => s?.scanning === false, 5000),
    sentinelScans: (is, ms = SENTINEL_EVERY_MS + 3000) => waitFor(() => get('/api/sentinel'), (s) => s?.scanning === is, ms),
    wardrive: () => waitFor(() => get('/api/wardrive'), (s) => s?.scanning === false, 5000),
  };
  await call('POST', '/api/sentinel/start', {});
  await call('POST', '/api/wardrive/start', {});
  for (const name of ['WiFi', 'WiFi Analyzer']) {
    await testOpensDuringAScan(watch, name);
    await testKeepsTheDesktopOut(watch, name);
    await testAllComesBack(watch, name);
  }
  await call('POST', '/api/sentinel/stop', {});
  await watch.sentinelScans(false);
  await testWardriveScansItself(watch);
  await testScanThatDoesNotEnd(watch);
  await call('POST', '/api/wardrive/stop', {});
  await call('POST', '/api/wardrive/clear', {});
}

const isRefusedFor = (r, app) => r.status === 503 && r.json?.error === 'busy' && r.json.app === app &&
  r.json.message === `Close ${app} on the watch to use it here`;

// The radio has one Wi-Fi scan and one Bluetooth scan, and both run when the app opens.
async function testOpensDuringAScan({ check, launch, scan, scanEnded, sentinelScans }, name) {
  await scan();
  const before = await scanEnded();
  await pause(1100);                                // the time of a scan has whole seconds
  const sentinel = await sentinelScans(true);
  await scan();
  const open = await launch(name);
  check(`${name} opens while the desktop and Sentinel scan, and pauses both`,
    sentinel.scanning && open?.app === name && open.paused.join() === 'background_scans' && open.gates['Wi-Fi'].required === 1 &&
      open.gates['Wi-Fi'].running, open);
  const after = await scanEnded();
  check('...the scan of the desktop has ended, with the result before it',
    after.scanning === false && after.ts === before.ts && after.networks.length === before.networks.length && before.networks.length > 0, after);
  check('...and so has that of Sentinel, which takes 3 s', (await sentinelScans(false, 500)).scanning === false);
}

async function testKeepsTheDesktopOut({ call, check, scan }, name) {
  const refused = [await scan(), await call('GET', '/api/net/channels'), await call('POST', '/api/ble/scan', { seconds: 1 }),
    await call('POST', '/api/wardrive/scan', {})];
  check(`...every scan of the desktop is refused, and the answer names ${name}`, refused.every((r) => isRefusedFor(r, name)), refused.map((r) => r.json));
}

async function testAllComesBack({ call, check, closeApp, scan, scanEnded, sentinelScans, wardrive }, name) {
  const before = await wardrive();
  const closed = await closeApp();
  check(`closing ${name} leaves nothing paused`, closed?.app === '' && closed.paused.length === 0 && closed.gates['Wi-Fi'].required === 0, closed);
  const last = await scanEnded(), again = await scan(), after = await scanEnded();
  check('...the desktop scans again', again.status === 202 && after.ts > last.ts && after.networks.length > 0, after);
  const drive = await call('POST', '/api/wardrive/scan', {}), logged = await wardrive();
  check('...a Wardrive session that was running logs again', drive.status === 202 && logged.running &&
    logged.networks[0]?.count === (before.networks[0]?.count ?? 0) + 1, { before: before.networks[0], logged: logged.networks[0] });
  check('...and Sentinel scans again by itself', (await sentinelScans(true)).scanning === true);
}

async function testWardriveScansItself({ call, check, launch, closeApp, wardrive }) {
  await call('POST', '/api/wardrive/clear', {});
  const open = await launch('Wardrive');
  const scan = await call('POST', '/api/wardrive/scan', {}), after = await wardrive();
  check('Wardrive pauses no scans, as its own is one of them: it logs while it is open',
    open?.app === 'Wardrive' && open.paused.length === 0 && scan.status === 202 && after.count > 0, { open, after });
  const closed = await closeApp();
  check('...and its session goes on after it closed', closed?.app === '' && (await wardrive()).running === true);
}

async function testScanThatDoesNotEnd(watch) {
  const { call, check, launch, scan, scanEnded } = watch;
  for (const name of ['WiFi', 'WiFi Analyzer']) {
    await call('POST', '/api/_dev/refuse', { resource: 'Background scans paused' });
    const state = await launch(name);
    const lines = (await call('GET', '/api/logs')).json.lines.map((line) => line.text);
    check(`${name} is refused when a scan does not end, and says why`,
      state?.app === '' && state.paused.length === 0 && state.gates['Wi-Fi'].required === 0 &&
        lines.at(-1) === `refused '${name}': A scan for the web desktop is running. Try again.`, { state, lines: lines.slice(-3) });
    await closeMessage(watch);
    const before = await scanEnded();
    await pause(1100);
    await scan();                                   // 202 also while scans are paused with no app open, so only a result counts
    const after = await scanEnded();
    check('...and the scans are not left paused: the desktop gets a new result', after.ts > before.ts && after.networks.length > 0, after);
  }
}
