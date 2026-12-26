// Unit tests of the desktop's connection for events (web/js/api.js), with a socket and a clock of their own: when does the
// page try again? Run by run_checks.sh.
import assert from 'node:assert/strict';
import { afterEach, beforeEach, mock, test } from 'node:test';

const PAUSING = [{ t: 'system.desktop.pausing', d: { app: 'Sample' } }, { t: 'system.wifi.pausing', d: { by: 'Bluetooth', app: 'BLE Scanner' } }];

// The watch's side of every connection the page opens. It says nothing until a test lets it.
let sockets, now;
class FakeSocket {
  constructor() { this.triedAt = now; this.isClosed = false; sockets.push(this); }
  close() { this.isClosed = true; }
  answer() { this.onopen?.(); this.say({ t: 'hello', d: {} }); }
  say(message) { this.onmessage?.({ data: JSON.stringify(message) }); }
  drop() { this.isClosed = true; this.onclose?.(); }
}
const last = () => sockets.at(-1);
// In steps, so that every timer sees the right time.
function pass(ms) { for (const end = now + ms; now < end;) { now += 100; mock.timers.tick(100); } }

// The seconds between the tries of the next `ms`; `react` is what the watch does with each of them.
function waits(ms, react = () => {}) {
  const from = sockets.length, start = now;
  for (const end = now + ms; now < end;) { const before = sockets.length; pass(100); if (sockets.length > before) react(last()); }
  return sockets.slice(from).map((socket, i, tries) => (socket.triedAt - (i ? tries[i - 1].triedAt : start)) / 1000);
}

let events, copies = 0;
beforeEach(async () => {
  sockets = []; now = 0;
  mock.timers.enable({ apis: ['setTimeout'] });
  Object.assign(globalThis, { WebSocket: FakeSocket, location: { protocol: 'http:', host: 'watch.local' } });
  ({ events } = await import(`../web/js/api.js?copy=${copies++}`));      // each test its own: it keeps its state
  events.start();
  last().answer();
});
afterEach(() => { events.stop(); mock.timers.reset(); });

test('after a drop the page waits longer from try to try', () => {
  assert.equal(events.status, 'open');
  last().drop();
  assert.equal(events.status, 'closed');
  assert.deepEqual(waits(100000, (socket) => socket.drop()), [1, 2, 4, 8, 16, 32, 32]);
});

for (const pausing of PAUSING) {
  test(`${pausing.t}: the page leaves by itself, the watch may be gone without a word`, () => {
    const socket = last();
    socket.say(pausing);
    assert.equal(socket.isClosed, true);
    assert.equal(events.status, 'closed');
  });

  test(`${pausing.t}: the page tries again every few seconds, also when nothing answers`, () => {
    last().say(pausing);
    const tries = waits(60000);
    assert.ok(tries.length >= 14 && Math.max(...tries) <= 4, `waits: ${tries}`);
    assert.ok(sockets.slice(0, -1).every((socket) => socket.isClosed), 'one try at a time');
    waits(4000, (socket) => socket.answer());
    assert.equal(events.status, 'open');
  });
}

test('after a pause everything is as before it', () => {
  last().say(PAUSING[0]);
  pass(1000);
  last().answer();
  last().drop();
  assert.deepEqual(waits(20000, (socket) => socket.drop()), [1, 2, 4, 8]);
});

test('a try that takes long is not given up without a pause', () => {
  last().drop();
  pass(1000);
  const slow = last();
  pass(30000);
  assert.equal(last(), slow);
  slow.answer();
  assert.equal(events.status, 'open');
});

test('an old connection that closes late does not disturb the new one', () => {
  const left = last();
  left.say(PAUSING[0]);
  pass(1000);
  const replaced = last();
  replaced.answer();
  events.reconnect();
  last().answer();
  for (const old of [left, replaced]) old.drop();
  assert.equal(events.status, 'open');
  assert.deepEqual(waits(60000), []);
});

test('the page does not take the seat back by itself', () => {
  last().say({ t: 'seat.lost', d: {} });
  last().drop();
  assert.equal(events.status, 'seat-lost');
  assert.deepEqual(waits(60000), []);
  events.reconnect();
  last().answer();
  assert.equal(events.status, 'open');
});
