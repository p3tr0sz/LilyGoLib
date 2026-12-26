#!/usr/bin/env node
// The screen of the watch in the simulator, which has no Bluetooth: the buttons answer, back leaves the Options page
// before the app, and opening and closing it many times leaves nothing behind.
//
//   node apps/ble-scanner/tests/ble_scanner_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
import { execFileSync } from 'node:child_process';
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ROUNDS = 20;
const MOST_ROUNDS = 100;
const MAY_GROW_BYTES = 20 * 1024;                      // in ROUNDS; half of one of the app's two device lists
const MAY_GROW_TASKS = 1;                              // macOS starts and ends a helper when it likes
const SETTLED_MS = 1500;
const SCAN_BUTTON = [250, 204], OPTIONS_ROW = [250, 309];
const CLEAR_BUTTON = [250, 353];                       // with the page scrolled to its end

const checks = new Checks();
const back = (watch) => watch.swipe(40, 220, 470, 220);
const run = (command, ...args) => execFileSync(command, args, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] });

async function isOpen(watch, expected) {
  let app;
  for (let i = 0; i < 20 && (app = await watch.openApp()) !== expected; i++) await sleep(250);
  return app === expected;
}

async function tapAndLook(watch, place, name) {
  await watch.tap(...place);
  await sleep(SETTLED_MS);
  return watch.picture(name);
}

async function buttonsAnswer(watch) {
  await watch.launch('BLE Scanner');
  await sleep(SETTLED_MS);
  const opened = await watch.picture('Opened');
  const scanned = await tapAndLook(watch, SCAN_BUTTON, 'After Scan now');
  checks.check('Scan now changes the status', !looksLike(scanned, opened), 'the screen is as before');
}

async function optionsPageClears(watch) {
  const before = await watch.picture('Before Options');
  const options = await tapAndLook(watch, OPTIONS_ROW, 'Options');
  checks.check('Options opens its page', !looksLike(options, before), 'the screen is as before');
  await watch.swipe(490, 330, 490, 130);
  await sleep(SETTLED_MS);
  await tapAndLook(watch, CLEAR_BUTTON, 'After Clear list');
  await back(watch);
  await sleep(SETTLED_MS);
  checks.check('back leaves the page, not the app', await isOpen(watch, 'BLE Scanner'), await watch.openApp());
  checks.check('Clear list changed the status', !looksLike(await watch.picture('Cleared'), before), 'the screen is as before');
  await back(watch);
  checks.check('the next back closes the app', await isOpen(watch, ''), await watch.openApp());
}

// Live bytes of the whole program; the memory the simulator itself reports is made up. null: not a Mac.
function liveBytes(pid) {
  if (process.platform !== 'darwin') return null;
  return +run('/usr/bin/heap', '-s', String(pid)).match(/All zones: \d+ nodes \((\d+) bytes\)/)[1];
}

async function whatIsLeft(watch) {
  await sleep(SETTLED_MS);
  const { held, holders } = await (await watch.call('GET', '/api/_dev/resources')).json();
  return {
    timers: (await (await watch.call('GET', '/api/_dev/sample')).json()).timers,
    tasks: run('/bin/ps', process.platform === 'darwin' ? '-M' : '-L', String(watch.sim.pid)).trim().split('\n').length - 1,
    resources: held.length + holders.Bluetooth,
    bytes: liveBytes(watch.sim.pid),
  };
}

// Every second time from the Options page.
async function openAndClose(watch, rounds) {
  let failed = 0;
  for (let round = 0; round < rounds; round++) {
    await watch.launch('BLE Scanner');
    if (!await isOpen(watch, 'BLE Scanner')) failed++;
    await sleep(700);
    if (round % 2) {
      await watch.tap(...OPTIONS_ROW);
      await sleep(700);
      await back(watch);
      await sleep(700);
    }
    await back(watch);
    if (!await isOpen(watch, '')) failed++;
  }
  return failed;
}

// The simulator itself grows by 400 KB with any app, in steps, and then stops. What the app leaves behind each time
// never stops: then no ROUNDS in a row are without growth.
async function closesManyTimes(watch) {
  let failed = await openAndClose(watch, ROUNDS);
  let before = await whatIsLeft(watch), after, grew;
  for (let rounds = ROUNDS; rounds < MOST_ROUNDS; rounds += ROUNDS) {
    failed += await openAndClose(watch, ROUNDS);
    after = await whatIsLeft(watch);
    grew = { timers: after.timers - before.timers, tasks: after.tasks - before.tasks, bytes: after.bytes - before.bytes };
    console.log(`       ${JSON.stringify(after)} after ${rounds + ROUNDS} rounds, more than ${ROUNDS} before: ${JSON.stringify(grew)}`);
    if (grew.timers <= 0 && grew.tasks <= MAY_GROW_TASKS && grew.bytes <= MAY_GROW_BYTES) break;
    before = after;
  }
  checks.check('opens and closes every time', failed === 0, `${failed} times it did not`);
  checks.check('...and leaves no timer behind', grew.timers <= 0, 'more timers each time');
  checks.check('...and no task', grew.tasks <= MAY_GROW_TASKS, 'more tasks each time');
  checks.check('...and gives its memory back', grew.bytes <= MAY_GROW_BYTES, 'less memory each time');
  checks.check('...and Bluetooth', after.resources === 0, 'it is still held');
}

async function opensAgainAtOnce(watch) {
  await watch.launch('BLE Scanner');
  await isOpen(watch, 'BLE Scanner');
  await back(watch);
  await watch.launch('BLE Scanner');
  checks.check('opens again right after closing', await isOpen(watch, 'BLE Scanner'), await watch.openApp());
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  await buttonsAnswer(watch);
  await optionsPageClears(watch);
  await closesManyTimes(watch);
  await opensAgainAtOnce(watch);
  watch.mustRun();
});
checks.exit();
