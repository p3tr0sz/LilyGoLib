#!/usr/bin/env node
// The screen of the watch in the simulator, which has no Bluetooth: the buttons answer, back leaves the Options page
// before the app, opening and closing it many times leaves nothing behind, and the simulator quits with it open.
// macOS only (tools/simulator_faults.mjs).
// Not in run_checks.sh: needs a simulator.
//
//   node apps/ble-scanner/tests/ble_scanner_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
import { execFileSync } from 'node:child_process';
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { REMEMBER_STACKS, blocksOfProgram } from '../../../tools/program_blocks.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ROUNDS = 20;
const ROUNDS_TO_SETTLE = 4;
const STRETCHES = 3;
const MAY_GROW_TASKS = 1;                              // macOS starts and ends a helper when it likes
const SETTLED_MS = 1500;
const QUITS_WITHIN_MS = 10000;
const SCAN_BUTTON = [250, 204], OPTIONS_ROW = [250, 309];
const CLEAR_BUTTON = [250, 353];                       // with the page scrolled to its end

const checks = new Checks();
const back = (watch) => watch.swipe(40, 220, 470, 220);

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

// By function alone: the mean size of texts, as in "f, 103.2 bytes", is another one each time.
function countByFunction(blocks) {
  const counts = {};
  for (const [block, count] of Object.entries(blocks)) {
    const name = block.replace(/, [\d.]+ bytes$/, '');
    counts[name] = (counts[name] ?? 0) + count;
  }
  return counts;
}

async function whatIsLeft(watch, faults) {
  await sleep(SETTLED_MS);
  const { held, holders } = await (await watch.call('GET', '/api/_dev/resources')).json();
  return {
    lvgl: await faults.lvglUse(),
    tasks: execFileSync('/bin/ps', ['-M', String(watch.sim.pid)], { encoding: 'utf8' }).trim().split('\n').length - 1,
    resources: held.length + holders.Bluetooth,
    blocks: countByFunction(blocksOfProgram(watch.sim.pid)),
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

function whatGrew(before, after) {
  const grown = Object.entries(after.blocks).filter(([one, count]) => count - (before.blocks[one] ?? 0) >= ROUNDS / 4);
  return {
    timers: after.lvgl.timers > before.lvgl.timers,
    'LVGL memory': after.lvgl.blocks - before.lvgl.blocks >= ROUNDS / 4,
    'other memory': grown.length ? grown : false,
    tasks: after.tasks > before.tasks + MAY_GROW_TASKS,
  };
}

// Now and then another part of the program has a few blocks more, such as events that wait. What the app leaves
// behind is more after every stretch, so one stretch without growth is enough.
async function closesManyTimes(watch, faults) {
  let failed = await openAndClose(watch, ROUNDS_TO_SETTLE), before = await whatIsLeft(watch, faults), left;
  for (let stretch = 0; stretch < STRETCHES; stretch++) {
    failed += await openAndClose(watch, ROUNDS);
    const after = await whatIsLeft(watch, faults), grew = whatGrew(before, after);
    left = Object.entries(grew).filter(([, more]) => more);
    console.log(`       ${JSON.stringify(before.lvgl)} before, ${JSON.stringify(after.lvgl)} after ${ROUNDS} rounds`);
    before = after;
    if (!left.length) break;
  }
  checks.check(`opens and closes ${ROUNDS} times`, failed === 0, `${failed} times it did not`);
  checks.check('...and leaves no timer, memory or task behind', !left.length, JSON.stringify(left));
  checks.check('...as far as the stacks tell', Object.keys(before.blocks).length > 0, 'the binary must be called `program`');
  checks.check('...and gives Bluetooth back', before.resources === 0, 'it is still held');
}

async function opensAgainAtOnce(watch) {
  await watch.launch('BLE Scanner');
  await isOpen(watch, 'BLE Scanner');
  await back(watch);
  await watch.launch('BLE Scanner');
  checks.check('opens again right after closing', await isOpen(watch, 'BLE Scanner'), await watch.openApp());
}

// The last one: the app is open, and the simulator quits as when its window is closed.
async function quitsWithTheAppOpen({ sim }) {
  const ended = new Promise((done) => sim.once('exit', (code, signal) => done(signal ?? code)));
  sim.kill('SIGTERM');
  const how = await Promise.race([ended, sleep(QUITS_WITHIN_MS).then(() => 'it still runs')]);
  checks.check('quits cleanly with the app open', how === 0, how);
}

const faults = new SimulatorFaults();
Object.assign(process.env, REMEMBER_STACKS);
try {
  await withFreshWatch({ program, port, pictures }, async (watch) => {
    await buttonsAnswer(watch);
    await optionsPageClears(watch);
    await closesManyTimes(watch, faults);
    await opensAgainAtOnce(watch);
    watch.mustRun();
    await quitsWithTheAppOpen(watch);
  });
} finally {
  faults.end();
}
checks.exit();
