#!/usr/bin/env node
// The screen in the simulator, for several positions of the watch: what is shown differs, the app goes with back, and
// after opening and closing it many times the sensor is off and no timer is left.
//
//   node apps/motion-sensor/tests/motion_sensor_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ROUNDS = 20;
const SETTLED_MS = 1500;
const POSITIONS = {                                    // what TWATCH_SIM_MOTION is set to (services/motion/sim/)
  level: '0,0,0', moved: '-10,30,45', 'at the edge': '45,90,-90', 'large numbers': '-180,-90,-180',
  'no value yet': 'silent', 'no sensor': 'missing',
};

const checks = new Checks();
const folder = mkdtempSync(join(tmpdir(), 'motion_sensor.'));
const output = join(folder, 'output');
const simulator = join(folder, 'simulator');           // the same one, with its output in a file
writeFileSync(simulator, `#!/bin/sh\nexec '${resolve(program)}' > '${output}'\n`, { mode: 0o755 });

const back = (watch) => watch.swipe(40, 220, 470, 220);
const countTimers = async (watch) => (await (await watch.call('GET', '/api/_dev/sample')).json()).timers;
const switched = () => readFileSync(output, 'utf8').split('\n').filter((line) => line.startsWith('[motion]'));

async function isOpen(watch, expected) {
  let app;
  for (let i = 0; i < 20 && (app = await watch.openApp()) !== expected; i++) await sleep(250);
  return app === expected;
}

function heldAs(position, work) {
  process.env.TWATCH_SIM_MOTION = POSITIONS[position];
  return withFreshWatch({ program: simulator, port, pictures }, work);
}

async function pictureOf(position) {
  return heldAs(position, async (watch) => {
    await watch.launch('Sensor');
    await sleep(SETTLED_MS);
    return watch.picture(position);
  });
}

async function everyPositionLooksDifferent() {
  const seen = {};
  for (const position of Object.keys(POSITIONS)) {
    const picture = await pictureOf(position);
    const same = Object.keys(seen).find((other) => looksLike(seen[other], picture));
    checks.check(`the screen shows "${position}"`, !same, `it looks like "${same}"`);
    seen[position] = picture;
  }
}

async function closesManyTimes(watch) {
  await sleep(SETTLED_MS);
  const timers = await countTimers(watch);
  let failed = 0;
  for (let round = 0; round < ROUNDS; round++) {
    await watch.launch('Sensor');
    if (!await isOpen(watch, 'Sensor')) failed++;
    await sleep(700);
    await back(watch);
    if (!await isOpen(watch, '')) failed++;
  }
  checks.check(`opens and closes ${ROUNDS} times`, failed === 0, `${failed} times it did not`);
  await sleep(SETTLED_MS);
  const after = await countTimers(watch);
  checks.check('...and leaves no timer behind', after <= timers, `${timers} before, ${after} after`);
  const wanted = Array(ROUNDS).fill(['[motion] on', '[motion] off']).flat();
  checks.check('...and the sensor went on and off each time', switched().join() === wanted.join(), switched().join());
  watch.mustRun();
}

try {
  await everyPositionLooksDifferent();
  await heldAs('moved', closesManyTimes);
} finally {
  rmSync(folder, { recursive: true, force: true });
}
checks.exit();
