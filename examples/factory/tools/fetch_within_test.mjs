// Unit tests of fetch_within.mjs, against a small server of its own. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { createServer } from 'node:http';
import { after, before, test } from 'node:test';
import { fetchWithin, NoAnswer } from './fetch_within.mjs';

const SOON_MS = 200, LONG_MS = 10000;
const ANSWERS = {
  '/good': (request, response) => response.end(`${request.method} ${request.headers.cookie}`),
  '/hangs': () => {},
  '/stops': (request, response) => response.write('the first half'),
};
let server, address;

before(async () => {
  server = createServer((request, response) => ANSWERS[request.url.split('?')[0]](request, response));
  await new Promise((done) => server.listen(0, '127.0.0.1', done));
  address = `http://127.0.0.1:${server.address().port}`;
});
after(() => {
  server.closeAllConnections();
  server.close();
});

test('an answer in time is passed on, and so are the options', async () => {
  const answer = await fetchWithin(LONG_MS, `${address}/good`, { method: 'PUT', headers: { cookie: 'a=1' }, body: 'x' });
  assert.equal(await answer.text(), 'PUT a=1');
});

test('no answer is an error that names the request', async () => {
  await assert.rejects(fetchWithin(SOON_MS, `${address}/hangs?path=1`, { method: 'DELETE' }),
    (error) => error instanceof NoAnswer && error.message === 'the watch did not answer DELETE /hangs within 0.2 s');
});

test('an answer that stops in the middle is an error too', async () => {
  const answer = await fetchWithin(SOON_MS, `${address}/stops`);
  await assert.rejects(answer.text(), { name: 'TimeoutError' });
});

test('a watch that is not there is another error, at once', async () => {
  const free = createServer();
  await new Promise((done) => free.listen(0, '127.0.0.1', done));
  const { port } = free.address();
  await new Promise((done) => free.close(done));
  await assert.rejects(fetchWithin(LONG_MS, `http://127.0.0.1:${port}/`), (error) => !(error instanceof NoAnswer));
});
