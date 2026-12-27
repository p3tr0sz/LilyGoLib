#!/usr/bin/env node
// withFreshWatch() talks to the simulator it started or to none: another one on the same port, or a
// simulator that ends early, stops the test. A call that fails says why. Shell scripts stand in for the simulator.
//
//   node tools/fresh_watch_test.mjs
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Checks, makeCard, sleep, withFreshWatch, withWatchOn } from './fresh_watch.mjs';

const checks = new Checks();
const folder = mkdtempSync(join(tmpdir(), 'fresh_watch_test.'));
const STARTED = join(folder, 'started');               // holds the process id of the stand-in

function standIn(name, thenDo) {
  const program = join(folder, name);
  writeFileSync(program, `#!/bin/sh\necho $$ > '${STARTED}'\n${thenDo}\n`, { mode: 0o755 });
  return program;
}

const listen = (server, port, host) => new Promise((done) => server.listen(port, host, () => done(server.address().port)));
const close = (server) => new Promise((done) => { server.close(done); server.closeAllConnections(); });

async function freePort() {
  const server = createServer();
  const port = await listen(server, 0, '127.0.0.1');
  await close(server);
  return port;
}

async function whenStarted() {
  while (!existsSync(STARTED) || !readFileSync(STARTED, 'utf8').trim()) await sleep(20);
  return +readFileSync(STARTED, 'utf8');
}

// Expects that the work is never reached, and an error that says why.
async function refuses(name, program, port, reason) {
  let worked = false;
  const error = await withFreshWatch({ program, port }, async () => { worked = true; }).then(() => null, (e) => e);
  checks.check(name, !worked && reason.test(error?.message), worked ? 'the test ran' : `the error was: ${error?.message}`);
}

// Another simulator: answers like the real one. onPair runs before it answers the last request.
const otherSimulator = (onPair) => createServer(async (request, answer) => {
  if (request.url === '/api/auth/pair') await onPair();
  answer.setHeader('set-cookie', 'session=other');
  answer.end('{"pin":"000000"}');
});

for (const host of ['127.0.0.1', '::1']) {
  const other = otherSimulator(() => {});
  const port = await listen(other, 0, host);
  await refuses(`a port taken on ${host} is refused`, standIn('sleeps', 'exec sleep 60'), port, /taken/);
  checks.check('  and nothing is started', !existsSync(STARTED), 'the program ran');
  rmSync(STARTED, { force: true });
  await close(other);
}

await refuses('a simulator that ends at once is noticed', standIn('ends', 'exit 3'), await freePort(), /ended \(3\)/);
rmSync(STARTED, { force: true });

// It takes the port after the check, and the simulator started here ends while the test pairs.
const port = await freePort();
const other = otherSimulator(async () => { process.kill(await whenStarted(), 'SIGKILL'); await sleep(200); });
const taken = whenStarted().then(() => listen(other, port, '127.0.0.1'));
await refuses('pairing with another simulator is noticed', standIn('sleeps', 'exec sleep 60'), port, /ended \(SIGKILL\)/);
await taken;
await close(other);

rmSync(STARTED, { force: true });

const PRINTS = standIn('prints', 'echo started; exec sleep 60');

// Pairs, and then has no time: 503, like the web server when the UI thread does not answer.
const busy = createServer((request, answer) => {
  answer.setHeader('set-cookie', 'session=busy');
  answer.statusCode = request.url === '/api/_dev/sample' ? 503 : 200;
  answer.end('{}');
});
const listening = whenStarted().then(() => listen(busy, port, '127.0.0.1'));
await withFreshWatch({ program: PRINTS, port }, async (watch) => {
  checks.check('a test can read what the simulator printed', watch.printed() === 'started\n', watch.printed());
  const fault = () => watch.call('GET', '/api/_dev/sample').then(() => new Error('it was answered'), (error) => error);
  const says = (name, error, status, reason) =>
    checks.check(name, error.status === status && reason.test(error.message), `${error.status}, ${error.message}`);
  says('an answer that is not ok has its status', await fault(), 503, /sample: 503 {}$/);
  await close(busy);
  says('a lost connection to a simulator that runs says so', await fault(), undefined, /sample: fetch failed \(\w+\), the simulator still runs$/);
  process.kill(watch.sim.pid, 'SIGKILL');
  says('a lost connection to a simulator that ends says how it ended', await fault(), undefined, /\(\w+\), the simulator ended \(SIGKILL\)$/);
}).catch((error) => checks.check('a call that fails says why', false, error.message));
await listening;

const card = makeCard();
const saves = standIn('saves', 'echo x >> saved\nexit 3');
for (let start = 0; start < 2; start++) await withWatchOn(card, { program: saves, port }, () => {}).catch(() => {});
checks.check('a watch started again has what it saved before', readFileSync(join(card, 'saved'), 'utf8') === 'x\nx\n', 'the card is another one');
rmSync(card, { recursive: true, force: true });

rmSync(folder, { recursive: true, force: true });
checks.exit();
