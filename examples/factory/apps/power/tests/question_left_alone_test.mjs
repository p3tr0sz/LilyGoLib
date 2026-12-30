#!/usr/bin/env node
// On the simulator of the watch: the question before the watch ends ("A recording is still running") when nobody answers it, and
// a watch that has no memory to ask.
//
//   node apps/power/tests/question_left_alone_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator. About 100 s: a question that nobody answers stays for a minute.
import { Checks, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SIM = { program, port, pictures };
const OPENS_MS = 1500, LOOKS_MS = 1500, NOBODY_IS_THERE_MS = 61 * 1000;
const POWER_OFF = [200, 110];
const TOO_LITTLE_TO_ASK = { free: 60000, largest: 30000, psram: 200000, psram_largest: 12000 };

const checks = new Checks();
const read = async (watch, path) => (await watch.call('GET', path)).json();
const mayGoDark = async (watch) => (await read(watch, '/api/_dev/display')).may_go_dark;
const shutdowns = async (watch) => (await read(watch, '/api/_dev/battery')).shutdowns;

async function holdPowerOff(watch) {
  await watch.hold(...POWER_OFF);
  await sleep(LOOKS_MS);
}

const whileRecording = (scene) => withFreshWatch(SIM, async (watch) => {
  await watch.call('POST', '/api/recorder/start', { path: '/sd/long.wav', max_s: 300 });
  await watch.launch('Power');
  await sleep(OPENS_MS);
  await scene(watch);
  watch.mustRun();
});

await whileRecording(async (watch) => {
  await holdPowerOff(watch);
  checks.check('the question keeps the light on', !await mayGoDark(watch), 'nothing does');
  await sleep(NOBODY_IS_THERE_MS);
  checks.check('after a minute without an answer it is gone, and nothing keeps the light on', await mayGoDark(watch), 'it is still there');
  checks.check('...and the watch is on', await shutdowns(watch) === 0, 'off');
});

await whileRecording(async (watch) => {
  await watch.call('POST', '/api/_dev/memory', TOO_LITTLE_TO_ASK);
  await watch.hold(...POWER_OFF);
  checks.check('without memory to ask the first hold does not switch it off', await shutdowns(watch) === 0, 'off');
  await holdPowerOff(watch);
  checks.check('...and the second one does', await shutdowns(watch) === 1, 'still on');
});

await whileRecording(async (watch) => {
  await watch.call('POST', '/api/_dev/memory', TOO_LITTLE_TO_ASK);
  await holdPowerOff(watch);
  await watch.picture('no memory to ask');
  await watch.call('POST', '/api/_dev/memory', { free: 100000, largest: 60000, psram: 4000000 });
  await holdPowerOff(watch);
  await watch.picture('asks with memory again');
  checks.check('with memory again the second hold asks', !await mayGoDark(watch), 'it does not');
  checks.check('...and the watch is on', await shutdowns(watch) === 0, 'off');
});
checks.exit();
