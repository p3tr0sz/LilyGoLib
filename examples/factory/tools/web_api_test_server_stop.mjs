// The part of web_api_test.mjs about requests that are running when the network link goes down, as for a Bluetooth app
// (simulator only, POST /api/_dev/network). Without a limit for them the UI thread waits for the server, the server for
// the UI thread, and the watch restarts after 20 s; here the simulator would never answer again.
import http from 'node:http';

export const FILE_BYTES = 8 * 1024 * 1024, PIECE = 64 * 1024;
const DOWN_MS = 300, STEADY = 1024 * 1024;      // bytes a second: slower than the test
const pause = (ms) => new Promise((done) => setTimeout(done, ms));

export async function testServerStop({ base, cookie, call, check, folder }) {
  console.log('requests that run when the link goes down');
  const url = (path, extra = '') => `/api/files/content?path=${encodeURIComponent(path)}${extra}`;
  const watch = {
    call, check, url,
    folder, big: `${folder}/big.bin`, small: `${folder}/small.txt`,
    // A request that stays open: `write` sends a piece of its body, `ended` tells how it ended.
    open: (method, path, headers = {}, onAnswer = () => {}) => openRequest(base, method, path, { ...headers, cookie }, onAnswer),
    reachable: async () => { try { return (await fetch(`${base}/api/caps`, { signal: AbortSignal.timeout(1000) })).ok; } catch { return false; } },
    lines: async () => ((await call('GET', '/api/logs')).json?.lines ?? []).map((line) => line.text),
    // The simulator, unlike the watch, takes requests while it waits for another one, and closes their connections.
    events: async () => listen(`${base.replace(/^http/, 'ws')}/api/events`, cookie),
    count: async (text) => { try { return (await watch.lines()).filter((line) => line === text).length; } catch { return 0; } },
  };
  watch.linkWentDownAndUp = async (how = {}) => {
    const before = await watch.count('[web] network link up');
    await call('POST', '/api/_dev/network', { down_ms: DOWN_MS, ...how });
    for (const end = Date.now() + 10000; Date.now() < end; await pause(100)) {
      if (await watch.reachable() && await watch.count('[web] network link up') > before) return true;
    }
    return false;
  };
  watch.linkStaysUp = async (why) => {
    const line = `[dev] the network link stays up: ${why}`, before = await watch.count(line);
    await call('POST', '/api/_dev/network', { down_ms: DOWN_MS });
    for (const end = Date.now() + 4000; Date.now() < end; await pause(100)) if (await watch.count(line) > before) return true;
    return false;
  };

  await call('PUT', url(watch.big), Buffer.alloc(FILE_BYTES, 'x'), { raw: true });
  for (const test of [testDownload, testStalledDownload, testUploads, testJobsForTheUiThread, testBusyRequest, testBusyRequestNobodyAsks,
    testFirmwareUpdate, testServerThatDoesNotStop, testIdleServerThatDoesNotStop]) {
    await test(watch);
    if (await watch.reachable()) continue;
    check('the simulator still answers', false, `after ${test.name}`);
    return;
  }
  await call('DELETE', `/api/files?path=${encodeURIComponent(folder)}&recursive=1`);
}

export function openRequest(base, method, path, headers, onAnswer) {
  let end;
  const ended = new Promise((done) => { end = done; });
  const request = http.request(base + path, { method, headers, agent: false }, (answer) => {
    let bytes = 0;
    answer.on('data', (data) => { bytes += data.length; });
    answer.on('end', () => end({ status: answer.statusCode, bytes }));
    answer.on('error', () => end({ status: 'cut', bytes }));
    onAnswer(answer);
  });
  request.on('error', () => end({ status: 'cut', bytes: 0 }));
  return { ended, write: (data) => request.write(data), end: () => request.end() };
}

async function listen(url, cookie) {
  const socket = new WebSocket(url, { headers: { cookie } }), topics = [];
  let isClosed = false;
  socket.onmessage = (event) => topics.push(JSON.parse(event.data).t);
  socket.onclose = () => { isClosed = true; };
  const within3s = async (isDone) => {
    for (const end = Date.now() + 3000; !isDone() && Date.now() < end; await pause(20));
    return isDone();
  };
  await within3s(() => topics.includes('hello'));
  return { got: (topic) => within3s(() => topics.includes(topic)), wasClosed: () => within3s(() => isClosed), close: () => socket.close() };
}

// The server is always about to read the next piece of the file.
export function readSteadily(answer) {
  const start = Date.now();
  let bytes = 0;
  answer.on('data', (data) => {
    bytes += data.length;
    const ahead = bytes / STEADY * 1000 - (Date.now() - start);
    if (ahead > 0) { answer.pause(); setTimeout(() => answer.resume(), ahead); }
  });
}

async function testDownload({ check, open, url, big, linkWentDownAndUp }) {
  const get = open('GET', url(big), {}, readSteadily);
  get.end();
  await pause(100);
  const isBack = await linkWentDownAndUp();
  const { status, bytes } = await get.ended;
  check('the link goes down during a download and comes back', isBack);
  check('...and the download ends early', status === 'cut' && bytes > 0 && bytes < FILE_BYTES, { status, bytes });
}

async function testStalledDownload({ check, open, url, big, linkWentDownAndUp }) {
  const get = open('GET', url(big), {}, (answer) => answer.pause());
  get.end();
  await pause(300);
  check('a browser that reads nothing does not hold the link up', await linkWentDownAndUp());
}

async function testUploads({ call, check, open, url, small, linkWentDownAndUp }) {
  await call('PUT', url(small), 'old', { raw: true });
  const replace = open('PUT', url(small), { 'content-length': 2 * PIECE });
  const added = `${small}.log`;
  await call('PUT', url(added), 'old', { raw: true });
  const add = open('PUT', url(added, '&offset=3'), { 'content-length': 2 * PIECE });
  for (const upload of [replace, add]) upload.write(Buffer.alloc(PIECE, 'n'));
  await pause(200);
  const isBack = await linkWentDownAndUp();
  const ends = [(await replace.ended).status, (await add.ended).status];
  check('the link goes down during two uploads and comes back', isBack && ends.join() === 'cut,cut', ends);
  const old = await call('GET', url(small)), rest = await call('GET', url(`${small}.tmp`)), kept = await call('GET', url(added));
  check('...a file that was being replaced is the old one, and nothing is left of the new one',
    old.text === 'old' && rest.status === 404, { old: old.text?.slice(0, 20), rest: rest.status });
  check('...a file that was being continued keeps what had arrived', kept.text === `old${'n'.repeat(PIECE)}`, kept.text?.length);
}

async function testJobsForTheUiThread({ call, check, linkWentDownAndUp }) {
  let isOver = false;
  const askAllTheTime = async () => {
    while (!isOver) { try { await call('GET', '/api/_dev/resources'); } catch { await pause(20); } }
  };
  const asking = [askAllTheTime(), askAllTheTime(), askAllTheTime()];
  let rounds = 0;
  while (rounds < 5 && await linkWentDownAndUp()) rounds++;
  isOver = true;
  await Promise.all(asking);
  check('the link goes down five times while requests ask the UI thread', rounds === 5, { rounds });
}

async function testBusyRequest({ check, open, reachable, linkStaysUp, linkWentDownAndUp }) {
  const body = JSON.stringify({ ms: 2500 });
  const slow = open('POST', '/api/_dev/slow', { 'content-type': 'application/json', 'content-length': body.length });
  slow.write(body);
  slow.end();
  await pause(100);
  check('a request that does not end keeps the link up, and the log says why', await linkStaysUp('The web desktop is busy. Try again.'));
  check('...new requests are answered while it runs', await reachable());
  check('...its own connection was cut', (await slow.ended).status === 'cut');
  await pause(2500);
  check('...its late end changes nothing: the next time the link goes down', await linkWentDownAndUp());
}

// Wi-Fi stops because nobody wants it any more, and nobody can refuse that.
async function testBusyRequestNobodyAsks({ check, open, count, linkWentDownAndUp }) {
  const RUNS_ON = '[web] the server runs on without a network: The web desktop is busy. Try again.', BUSY_MS = 5000;
  const body = JSON.stringify({ ms: BUSY_MS }), start = Date.now(), before = await count(RUNS_ON);
  const slow = open('POST', '/api/_dev/slow', { 'content-type': 'application/json', 'content-length': body.length });
  slow.write(body);
  slow.end();
  await pause(100);
  const isBack = await linkWentDownAndUp({ unasked: true }), took = Date.now() - start;
  check('a link that must go down does not wait for a request that does not end', isBack && took < BUSY_MS - 1000, { isBack, took });
  check('...the log says that the server runs on', await count(RUNS_ON) === before + 1);
  await slow.ended;
  await pause(BUSY_MS - (Date.now() - start) + 100);
  check('...and the next time the link goes down as always', await linkWentDownAndUp());
}

async function testFirmwareUpdate({ check, open, linkStaysUp, linkWentDownAndUp }) {
  const update = open('POST', '/api/ota/upload', { 'content-length': 2 * PIECE });
  update.write(Buffer.concat([Buffer.from([0xE9]), Buffer.alloc(PIECE - 1)]));
  await pause(200);
  check('a firmware update that is being written keeps the link up, and the log says why',
    await linkStaysUp('A firmware update is being written. Try again when it is done.'));
  update.write(Buffer.alloc(PIECE));
  update.end();
  const { status } = await update.ended;
  check('...and it is written to its end', status === 200, status);
  check('...after that the link goes down', await linkWentDownAndUp());
}

// As when its thread does not let go of a connection. Nothing known makes it do that (web_server_stop.h).
async function testServerThatDoesNotStop({ call, check, count, events, lines, small, url, linkStaysUp, linkWentDownAndUp }) {
  const times = async (how) => (await lines()).filter((line) => how.test(line)).length;
  const RUNS_ON = '[web] the server runs on without a network: The web desktop does not stop. Try again.';
  const before = await count(RUNS_ON);
  await call('POST', '/api/_dev/refuse', { resource: 'Web server' });
  check('a server that does not stop keeps the link up when it is asked', await linkStaysUp('The web desktop does not stop. Try again.'));
  const desktop = await events();
  await call('POST', '/api/_dev/refuse', { resource: 'Web server' });
  check('a server that does not stop runs on, and the log says so', await linkWentDownAndUp({ unasked: true }) && await count(RUNS_ON) === before + 1);
  check('...and how long each part took', await times(/^\[web\] the server did not stop after \d+ ms: requests \d+, server \d+ \(limit\)$/) === 2);
  check('...it has lost its connections', await desktop.wasClosed());
  const again = await events();
  await call('PUT', url(small), 'new', { raw: true });
  check('...a desktop that connects again gets its events', await again.got('files.changed'));
  check('...the next time it stops', await linkWentDownAndUp() && await again.wasClosed() && await count(RUNS_ON) === before + 1);
  check('...and says how long that took', await times(/^\[web\] the server stopped after \d+ ms: requests \d+, server \d+$/) > 0);
}

// Without a desktop and without requests the server switches itself off.
async function testIdleServerThatDoesNotStop({ call, check, count, reachable, folder }) {
  const STAYS_ON = '[web] the server stays on: The web desktop does not stop. Try again.', IDLE_S = 3;
  const before = await count(STAYS_ON), { web_idle_off_s: usual } = (await call('GET', '/api/settings')).json;
  await call('POST', '/api/recorder/start', { path: `${folder}/idle.wav` });
  await call('POST', '/api/_dev/refuse', { resource: 'Web server' });
  await call('POST', '/api/_dev/pairing', { open: false });     // it waits for a new browser otherwise
  await call('PATCH', '/api/settings', { web_idle_off_s: IDLE_S });
  await pause((IDLE_S + 1.5) * 1000);         // it tries once, and not again before another IDLE_S
  check('an idle server that does not stop stays on', await reachable());
  await call('PATCH', '/api/settings', { web_idle_off_s: usual });
  check('...and the log says why', await count(STAYS_ON) === before + 1);
  check('...what the desktop had started goes on', (await call('GET', '/api/recorder')).json?.state === 'recording');
  await call('POST', '/api/recorder/stop', {});
}
