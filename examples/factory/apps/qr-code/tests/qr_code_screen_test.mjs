#!/usr/bin/env node
// The screen of the watch: every template shows its code, the list goes back to the app, and opening and
// closing the app many times leaves nothing behind.
//
//   node apps/qr-code/tests/qr_code_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ROUNDS = 20;
const SETTLED_MS = 1500;
const SHOW_ROW = [250, 345];                           // with the page scrolled to its end
const LIST_ROWS = { Device: [250, 109], WiFi: [250, 209], Website: [250, 309] };   // the simulator has no GNSS

const checks = new Checks();
const back = (watch) => watch.swipe(40, 220, 470, 220);
const countTimers = async (watch) => (await (await watch.call('GET', '/api/_dev/sample')).json()).timers;

async function isOpen(watch, expected) {
  let app;
  for (let i = 0; i < 20 && (app = await watch.openApp()) !== expected; i++) await sleep(250);
  return app === expected;
}

async function openAtEnd(watch) {
  await watch.launch('QR Code');
  await sleep(SETTLED_MS);
  await watch.swipe(490, 330, 490, 130);
  await sleep(SETTLED_MS);
}

async function pick(watch, name) {
  await watch.tap(...SHOW_ROW);
  await sleep(SETTLED_MS);
  await watch.tap(...LIST_ROWS[name]);
  await sleep(SETTLED_MS);
  return watch.picture(name);
}

async function showsEveryTemplate(watch) {
  await openAtEnd(watch);
  const device = await watch.picture('Device first');
  const wifi = await pick(watch, 'WiFi');
  checks.check('WiFi shows another code', !looksLike(wifi, device), 'the screen is as before');
  const website = await pick(watch, 'Website');
  checks.check('Website shows another code', !looksLike(website, wifi) && !looksLike(website, device), 'the screen is as before');
}

async function backClosesTheListFirst(watch) {
  await watch.tap(...SHOW_ROW);
  await sleep(SETTLED_MS);
  await back(watch);
  await sleep(SETTLED_MS);
  checks.check('back closes the list, not the app', await isOpen(watch, 'QR Code'), await watch.openApp());
  await back(watch);
  checks.check('the next back closes the app', await isOpen(watch, ''), await watch.openApp());
}

async function closesManyTimes(watch) {
  await sleep(SETTLED_MS);
  const timers = await countTimers(watch);
  let failed = 0;
  for (let round = 0; round < ROUNDS; round++) {
    await watch.launch('QR Code');
    if (!await isOpen(watch, 'QR Code')) failed++;
    await sleep(700);
    await back(watch);
    if (!await isOpen(watch, '')) failed++;
  }
  checks.check(`opens and closes ${ROUNDS} times`, failed === 0, `${failed} times it did not`);
  await sleep(SETTLED_MS);
  const after = await countTimers(watch);
  checks.check('...and leaves no timer behind', after <= timers, `${timers} before, ${after} after`);
}

async function backWithNoAppOpen(watch) {
  await back(watch);
  await sleep(SETTLED_MS);
  checks.check('a further back does nothing', await isOpen(watch, ''), await watch.openApp());
  await watch.launch('QR Code');
  checks.check('...and the app opens again', await isOpen(watch, 'QR Code'), await watch.openApp());
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  await showsEveryTemplate(watch);
  await backClosesTheListFirst(watch);
  await closesManyTimes(watch);
  await backWithNoAppOpen(watch);
  watch.mustRun();
});
checks.exit();
