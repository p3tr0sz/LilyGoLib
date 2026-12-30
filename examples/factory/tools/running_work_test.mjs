#!/usr/bin/env node
// What each writer says that it is doing, as the question before the watch ends names it: "An update is still running". The
// simulator tells it in GET /api/_dev/battery. Track Log does not record in the simulator: running_work_kinds_test.py.
//
//   node tools/running_work_test.mjs <simulator binary> <port>
// Not in run_checks.sh: needs a simulator.
import { request } from 'node:http';
import { Checks, sleep, withFreshWatch } from './fresh_watch.mjs';
import { slowUpload } from './slow_upload.mjs';

const [program, port] = process.argv.slice(2);
const LOOK_EVERY_MS = 50, LIMIT_MS = 5000;
const SLOW_CARD_MS = 700;
const FIRMWARE_BYTES = 8192, FIRST_BYTE_OF_FIRMWARE = 0xE9;

const checks = new Checks();

const running = async (watch) => (await (await watch.call('GET', '/api/_dev/battery')).json()).running.join(' and ');

async function becomes(watch, expected) {
  const end = Date.now() + LIMIT_MS;
  let now;
  while ((now = await running(watch)) !== expected && Date.now() < end) await sleep(LOOK_EVERY_MS);
  return now;
}

async function firmwareUpload(watch) {
  const half = Buffer.alloc(FIRMWARE_BYTES / 2, FIRST_BYTE_OF_FIRMWARE);
  const upload = request(`${watch.base}/api/ota/upload`,
    { method: 'POST', headers: { cookie: watch.cookie(), 'content-length': FIRMWARE_BYTES } });
  const answered = new Promise((done, failed) => {
    upload.on('response', (answer) => { answer.resume(); done(); });
    upload.on('error', failed);
  });
  upload.write(half);
  return () => { upload.end(half); return answered; };
}

const slowCard = (watch, card_ms) => watch.call('POST', '/api/_dev/parts', { card_ms });

// `begins` starts it and returns how to end it, if it does not end by itself.
const WRITERS = [
  { name: 'a recording of the desktop', is: 'recording', async begins(watch) {
    await watch.call('POST', '/api/recorder/start', { path: '/sd/a.wav', max_s: 60 });
    return () => watch.call('POST', '/api/recorder/stop', {});
  } },
  { name: 'Wardrive', is: 'recording', async begins(watch) {
    await watch.call('POST', '/api/wardrive/start', {});
    return () => watch.call('POST', '/api/wardrive/stop', {});
  } },
  { name: 'a file from the desktop', is: 'transfer', begins: async (watch) => slowUpload(watch).finish },
  { name: 'a copy on the card', is: 'transfer', async begins(watch) {
    await slowCard(watch, SLOW_CARD_MS);
    const copy = watch.call('POST', '/api/files/copy', { from: '/sd/web/index.html', to: '/sd/copy.html' });
    return async () => { await copy; await slowCard(watch, 0); };
  } },
  { name: 'a file from another watch', is: 'transfer', async begins(watch) {
    await watch.call('POST', '/api/_dev/link', { rx: { name: 'a.bin', size: 1 }, slow: true });
  } },
  { name: 'a file to another watch', is: 'transfer', async begins(watch) {
    await watch.call('POST', '/api/_dev/link', { peer: 'Other' });
    const { peers } = await (await watch.call('GET', '/api/link')).json();
    await watch.call('POST', '/api/link/send', { path: '/sd/web/index.html', to_mac: peers[0].mac });
  } },
  { name: 'new firmware', is: 'update', begins: firmwareUpload },
  { name: 'an update of the desktop', is: 'update', async begins(watch) {
    await slowCard(watch, SLOW_CARD_MS);
    await watch.call('POST', '/api/desktop/install', { source: 'card' });
    return () => slowCard(watch, 0);
  } },
];

await withFreshWatch({ program, port }, async (watch) => {
  const before = await becomes(watch, '');            // the desktop looks for an update when the card is there
  checks.check('nothing runs', before === '', before);
  for (const { name, is, begins } of WRITERS) {
    const end = await begins(watch);
    const during = await becomes(watch, is);
    checks.check(`${name} is a kind of ${is}`, during === is, during || 'nothing runs');
    await end?.();
    const after = await becomes(watch, '');
    checks.check('...until its end', after === '', after);
  }
  watch.mustRun();
});
checks.exit();
