#!/usr/bin/env node
// No app of the simulator leaves a widget, a style or a timer behind in LVGL when it is opened again and again
// (left_behind.mjs). About three minutes; it starts the simulator itself, on a fresh card.
// Not in run_checks.sh: needs a simulator.
//
//   node tools/app_leaks_test.mjs <simulator binary> <port> [<app>...]
import { Checks, sleep, withFreshWatch } from './fresh_watch.mjs';
import { faultOfApp } from './left_behind.mjs';

const [program, port, ...only] = process.argv.slice(2);
// By name, with the reason. Any other app that does not open or close is a failed check.
const NOT_TRIED = { Mic: 'its error screen has no way back without a microphone, and the simulator has none' };
const SETTLED_MS = 1500;
const checks = new Checks();

async function appsOf(watch) {
  const { known } = await (await watch.call('GET', '/api/_dev/soak')).json();
  for (const [name, reason] of Object.entries(NOT_TRIED)) {
    checks.check(`${name} is not tried: ${reason}`, known.includes(name), 'there is no such app, so take it off the list');
  }
  return known.filter((name) => !(name in NOT_TRIED));
}

await withFreshWatch({ program, port, pictures: null }, async (watch) => {
  await sleep(SETTLED_MS);
  await watch.wake();
  await sleep(SETTLED_MS);
  const apps = only.length ? only : await appsOf(watch);
  checks.check('there are apps to try', apps.length > 0, 'the simulator knows none');
  for (const name of apps) {
    const fault = await faultOfApp({ state: watch.resources, launch: watch.launch, swipe: watch.swipe, sleep }, name);
    checks.check(`${name} leaves nothing behind`, !fault, fault);
  }
}).catch((error) => checks.check('every app was tried', false, error.message));
checks.exit();
