// Unit tests of headless_chrome.mjs: whatever Chrome fails to do, the test that uses it hears of it soon, and nothing
// of Chrome is left. A small program stands in for Chrome. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { after, test } from 'node:test';
import { ChromeIsGone, HeadlessChrome } from './headless_chrome.mjs';

const folder = mkdtempSync(join(tmpdir(), 'headless_chrome_test.'));
after(() => rmSync(folder, { recursive: true, force: true }));

// Answers every command with what a test needs, but does not answer Test.silence and ends at Test.end. FAULT says what
// else it does wrong.
const STAND_IN = `
import { createHash } from 'node:crypto';
import { writeFileSync } from 'node:fs';
import { createServer } from 'node:http';
const profile = process.argv.find((a) => a.startsWith('--user-data-dir=')).split('=')[1];
if (FAULT === 'ends at once') process.exit(1);
if (FAULT === 'ignores the end') process.on('SIGTERM', () => {});
const say = (socket, message) => {
  const text = Buffer.from(JSON.stringify(message));
  socket.write(Buffer.concat([Buffer.from([0x81, text.length]), text]));
};
const server = createServer().on('upgrade', (request, socket) => {
  if (FAULT === 'does not connect') return;
  if (FAULT === 'hangs up') return socket.destroy();
  const accept = createHash('sha1').update(request.headers['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  socket.write('HTTP/1.1 101 Switching Protocols\\r\\nUpgrade: websocket\\r\\nConnection: Upgrade\\r\\nSec-WebSocket-Accept: ' + accept + '\\r\\n\\r\\n');
  socket.on('error', () => {});
  let bytes = Buffer.alloc(0);
  socket.on('data', (more) => {
    bytes = Buffer.concat([bytes, more]);
    while (bytes.length > 6) {                 // short masked frames with a length of one or of three bytes
      const long = (bytes[1] & 127) === 126, start = long ? 8 : 6;
      const length = long ? bytes.readUInt16BE(2) : bytes[1] & 127;
      if (bytes.length < start + length) return;
      const text = Buffer.from(bytes.subarray(start, start + length).map((byte, i) => byte ^ bytes[start - 4 + i % 4]));
      const isText = (bytes[0] & 15) === 1;
      bytes = bytes.subarray(start + length);
      if (!isText) continue;
      const { id, method, sessionId } = JSON.parse(text);
      if (method === 'Test.end') process.exit(0);
      if (method === 'Test.silence') continue;
      if (method === 'Test.event') say(socket, { method: 'Test.happened', params: { a: 1 } });
      say(socket, { id, result: { targetId: 'target', sessionId: sessionId ?? 'page' } });
    }
  });
});
if (FAULT !== 'does not listen') server.listen(0, '127.0.0.1', () => writeFileSync(profile + '/DevToolsActivePort', server.address().port + '\\n/devtools'));
else setInterval(() => {}, 1000);
`;

// On a busy computer the stand-in takes seconds to start. So only a test that waits for a limit has a short one, and the
// shell notes the process before the rest of the stand-in is loaded.
const LONG_MS = 60000, SILENT_START_MS = 3000, SILENCE_MS = 2000;
let made = 0;
function standIn(fault = '') {
  const name = join(folder, `chrome${++made}`), started = `${name}.started`;
  writeFileSync(`${name}.mjs`, `const FAULT = ${JSON.stringify(fault)};\n${STAND_IN}`);
  writeFileSync(name, `#!/bin/sh\necho "$$ $*" > '${started}'\nexec '${process.execPath}' '${name}.mjs' "$@"\n`, { mode: 0o755 });
  return { program: name, startsMs: LONG_MS, answersMs: LONG_MS, started };
}

const runs = (pid) => { try { process.kill(pid, 0); return true; } catch { return false; } };
function assertNothingIsLeft({ started }) {
  const [, pid, profile] = readFileSync(started, 'utf8').match(/^(\d+) .*--user-data-dir=(\S+)/);
  assert.equal(runs(+pid), false, 'it still runs');
  assert.equal(existsSync(profile), false, 'its profile is still there');
}

test('a command is answered, on the page that was opened, and events are told', async () => {
  const events = [];
  const chrome = standIn();
  const page = await HeadlessChrome.start({ ...chrome, onEvent: (event) => events.push(event) });
  assert.deepEqual(await page.send('Test.event'), { id: 5, result: { targetId: 'target', sessionId: 'page' } });
  assert.deepEqual(events, [{ method: 'Test.happened', params: { a: 1 } }]);
  await page.stop();
  assertNothingIsLeft(chrome);
});

test('a command without an answer fails after the time limit, and every one after it at once', async () => {
  const chrome = standIn();
  const page = await HeadlessChrome.start({ ...chrome, answersMs: SILENCE_MS });
  const silence = { name: 'Error', message: 'Chrome did not answer Test.silence within 2 s' };
  await assert.rejects(Promise.all([page.send('Test.silence'), page.send('Test.silence')]), silence);
  const before = Date.now();
  const error = await page.send('Test.anything').catch((e) => e);
  assert.ok(error instanceof ChromeIsGone && Date.now() - before < SILENCE_MS / 2);
  assert.equal(error.message, silence.message);
  await page.stop();
  assertNothingIsLeft(chrome);
});

test('a Chrome that ends is noticed before the time limit', async () => {
  const chrome = standIn();
  const page = await HeadlessChrome.start(chrome);
  await assert.rejects(page.send('Test.end'), ChromeIsGone);
  await page.stop();
  assertNothingIsLeft(chrome);
});

test('a Chrome that does not end when it is asked to is killed', async () => {
  const chrome = standIn('ignores the end');
  const page = await HeadlessChrome.start(chrome);
  await page.stop();
  assertNothingIsLeft(chrome);
});

for (const [fault, reason, startsMs] of [
  ['does not listen', /did not start within 3 s/, SILENT_START_MS], ['does not connect', /did not start within 3 s/, SILENT_START_MS],
  ['hangs up', /closed the connection/, LONG_MS], ['ends at once', /ended/, LONG_MS]]) {
  test(`a Chrome that ${fault} did not start`, async () => {
    const chrome = standIn(fault);
    await assert.rejects(HeadlessChrome.start({ ...chrome, startsMs }), (e) => e instanceof ChromeIsGone && reason.test(e.message));
    assertNothingIsLeft(chrome);
  });
}

test('a Chrome that is not there did not start', async () => {
  await assert.rejects(HeadlessChrome.start({ ...standIn(), program: join(folder, 'nothing') }), ChromeIsGone);
});
