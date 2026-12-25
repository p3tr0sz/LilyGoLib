// Unit tests of watch_client.mjs: a watch that is busy, away, cut off or not there. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { fakeClock } from './fake_clock.mjs';
import { WatchClient } from './watch_client.mjs';

const answer = (text, status = 200, headers = {}) => async () => new Response(text, { status, headers });
const refused = async () => { throw Object.assign(new TypeError('fetch failed'), { cause: { code: 'ECONNREFUSED' } }); };
// As fetch() shows a connection that ends before all of the body has arrived.
const cutOff = async () => new Response(new ReadableStream({
  start(body) { body.enqueue(new TextEncoder().encode('{"state":"wai')); body.error(new TypeError('terminated')); },
}));

// A watch that does each of `answers` in turn, and the last one for good.
function client(...answers) {
  const said = [], asked = [], clock = fakeClock();
  const fetch = (url, options) => {
    asked.push({ url, ...options });
    return (answers.length > 1 ? answers.shift() : answers[0])();
  };
  return { watch: new WatchClient('http://watch/', { say: (line) => said.push(line), fetch, clock }), said, asked, clock };
}

test('an answer is given as its JSON, and nothing is said', async () => {
  const { watch, said, asked } = client(answer('{"state":"idle"}'));
  assert.deepEqual(await watch.get('/api/x'), { state: 'idle' });
  assert.equal(asked[0].url, 'http://watch/api/x');
  assert.deepEqual(said, []);
});

test('an answer that is cut off is no answer: it is asked again', async () => {
  const { watch, asked } = client(cutOff, answer('{"state":'), answer(''), answer('{"state":"done"}'));
  assert.deepEqual(await watch.get('/api/x'), { state: 'done' });
  assert.equal(asked.length, 4);
});

test('a request with a body is sent again too when its answer did not arrive', async () => {
  const { watch, asked } = client(cutOff, answer('{}'));
  await watch.post('/api/x', { times: 2 });
  assert.deepEqual(asked.map((request) => request.body), ['{"times":2}', '{"times":2}']);
});

test('a refusal is final and has its status and message, cut off or not', async () => {
  await assert.rejects(client(answer('{"message":"no such app"}', 404)).watch.get('/api/x'),
    { status: 404, message: 'GET /api/x: 404 no such app' });
  await assert.rejects(client(answer('{"mess', 409)).watch.get('/api/x'), { status: 409 });
});

test('a watch that never answers is given up after 30 s, and it says at once what it waits for', async () => {
  const { watch, said, clock } = client(refused);
  await assert.rejects(watch.get('/api/caps'), /no answer from http:\/\/watch \(ECONNREFUSED\)/);
  assert.equal(clock.now(), 30000);
  assert.deepEqual(said, ['waiting up to 30 s: no answer from http://watch (ECONNREFUSED)']);
});

test('a watch that has answered before gets 10 minutes, and a line after half a minute', async () => {
  const { watch, said, clock } = client(answer('{}'), refused);
  await watch.get('/api/caps');
  await assert.rejects(watch.get('/api/x'));
  assert.equal(clock.now(), 600000);
  assert.deepEqual(said, ['waiting up to 10 min: no answer from http://watch (ECONNREFUSED)']);
});

test('a busy watch has answered, so it is not given up after 30 s', async () => {
  const { watch, clock } = client(...Array(20).fill(answer('{}', 503)), answer('{"ok":true}'));
  assert.deepEqual(await watch.get('/api/caps'), { ok: true });
  assert.equal(clock.now(), 60000);
});

test('a short absence is not worth a line', async () => {
  const { watch, said } = client(answer('{}'), refused, refused, answer('{}'));
  await watch.get('/api/caps');
  await watch.get('/api/x');
  assert.deepEqual(said, []);
});

test('after pairing every request carries the session', async () => {
  const { watch, asked } = client(answer('{"ok":true}', 200, { 'set-cookie': 'session=abc; HttpOnly' }), answer('{}'));
  await watch.pair('123456');
  await watch.get('/api/x');
  assert.equal(asked[0].body, '{"pin":"123456"}');
  assert.equal(asked[1].headers.cookie, 'session=abc');
});
