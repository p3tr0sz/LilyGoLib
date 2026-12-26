#!/usr/bin/env node
// LVGL's memory in the simulator is the simulated PSRAM, as on the watch. So an app that finds none for its page closes
// again, whatever a finger is doing to the watch face meanwhile, and an app has room for its pictures after the app list
// has made its own. Where the watch would restart, because a check of LVGL failed, the simulator ends.
// Not in run_checks.sh: needs a simulator.
//
//   node tools/lvgl_memory_test.mjs <simulator binary> <port> [<folder for pictures>]
import { Checks, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SETTLED_MS = 1500;
const ALARM_BUTTON = { x: 82, y: 338 };
const ROUNDS = 24;
const FINGER_IS_DOWN_MS = [60, 100, 140, 180];         // it stays for longer than any of these
const EYES_LOOK_AROUND_MS = 25000;                     // about ten moods, of which some turn the eyes
const HANGS_MS = 15000;                                // however busy the computer is
const checks = new Checks();

// What happened to the sample app, which only the UI thread can say: 503 when it does not answer the web server.
async function trace(watch) {
  const end = Date.now() + HANGS_MS;
  for (;;) {
    try {
      return (await (await watch.call('GET', '/api/_dev/sample')).json()).trace;
    } catch (error) {
      await sleep(300);
      watch.mustRun();
      if (Date.now() > end) throw error.status === 503 ? new Error(`the UI thread hangs (${error.message})`) : error;
    }
  }
}

async function start(watch) {
  await sleep(SETTLED_MS);
  await watch.wake();
  await sleep(SETTLED_MS);
}

async function fingerOnTheFaceWithoutMemory(watch) {
  await start(watch);
  for (let round = 0; round < ROUNDS; round++) {
    await watch.call('POST', '/api/input', { type: 'long', ...ALARM_BUTTON });
    await sleep(FINGER_IS_DOWN_MS[round % FINGER_IS_DOWN_MS.length]);
    await watch.call('POST', '/api/_dev/sample', { action: 'open_without_memory' }).catch(() => {});       // trace() says why
    await sleep(SETTLED_MS);
    const told = (await trace(watch)).join(', ');
    if (!told.endsWith('page gone, resource back')) throw new Error(`round ${round + 1}: ${told}`);
  }
}

async function eyesAfterTheAppList(watch) {
  await start(watch);
  await watch.swipe(250, 380, 250, 60);
  await sleep(SETTLED_MS);
  for (let i = 0; i < 4; i++) {                        // every row makes a picture of itself
    await watch.swipe(250, 330, 250, 130);
    await sleep(SETTLED_MS);
  }
  await watch.launch('Music Eyes');
  for (const end = Date.now() + EYES_LOOK_AROUND_MS; Date.now() < end; await sleep(500)) await trace(watch);
  await watch.picture('eyes');
  if (await watch.openApp() !== 'Music Eyes') throw new Error(`open: "${await watch.openApp()}"`);
}

async function drawingWithoutAnyMemory(watch) {
  await start(watch);
  await watch.call('POST', '/api/_dev/memory', { psram: 0 }).catch(() => {});       // it may end before it answers
  await watch.swipe(250, 380, 250, 60).catch(() => {});                             // to the app list
  for (const end = Date.now() + HANGS_MS; !watch.sim.signalCode && Date.now() < end; await sleep(300));
  if (watch.sim.signalCode !== 'SIGABRT') throw new Error(`ended by ${watch.sim.signalCode}`);
}

const TESTS = {
  [`an app without memory closes under a finger on the watch face, ${ROUNDS} times`]: fingerOnTheFaceWithoutMemory,
  'Music Eyes looks around after the app list was scrolled': eyesAfterTheAppList,
  'without any memory a failed check of LVGL ends the simulator': drawingWithoutAnyMemory,
};
for (const [name, test] of Object.entries(TESTS)) {
  const fault = await withFreshWatch({ program, port, pictures }, test).then(() => '', (error) => error.message);
  checks.check(name, !fault, fault);
}
checks.exit();
