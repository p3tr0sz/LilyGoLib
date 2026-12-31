#!/usr/bin/env node
// The app, services/clock/, the ring page and settings.json together, on the simulator of the watch: a timer goes on and
// rings while the app is closed; which recent lengths are saved, in which order, also with a file that cannot be written or
// that is damaged; and what is left of it all after a restart. The test moves the clock, so nothing takes as long as it says.
//
//   node apps/timer/tests/timer_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator. macOS only.
import { mkdirSync, readFileSync, rmdirSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from '../../../tools/fresh_watch.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ALERT = 15;                                      // the effect of a ring (services/haptics/)
const SETTLED_MS = 1500, MINUTE_MS = 60000;
const RINGS_WITHIN_MS = 8000, SILENT_FOR_MS = 2000;
const MOST_SWIPES = 8;
const ONE_MINUTE = [90, 130];                          // on the page at its top
const THREE_MINUTES_BELOW_ONE_TIMER = [220, 260];
const RECENT = [[90, 230], [250, 230], [410, 230]], CUSTOM = [250, 350];       // on the page at its end
const PLAY = [250, 350], CANCEL = [135, 363], SMALL = [251, 363], PAUSE = [367, 363], STOP = [250, 330];

const checks = new Checks();
const faults = new SimulatorFaults();
const card = makeCard();
const settingsFile = join(card, 'sim_flash/config/settings.json');
const refusal = `${settingsFile}.tmp`;                 // a folder of this name, and the file cannot be written

const read = (file) => JSON.parse(readFileSync(file, 'utf8'));
const saved = () => read(settingsFile).timer_recent;
const save = (lengths) => writeFileSync(settingsFile, JSON.stringify({ ...read(settingsFile), timer_recent: lengths }));

const on = (work) => withWatchOn(card, { program, port, pictures }, async (watch) => {
  await sleep(SETTLED_MS);
  await work(watch);
});

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

async function tap(watch, place) {
  await watch.tap(...place);
  await sleep(SETTLED_MS);
}

async function open(watch) {
  await watch.wake();
  await watch.launch('Timer');
  await sleep(SETTLED_MS);
}

async function close(watch) {
  await watch.swipe(40, 250, 470, 250);
  for (let i = 0; i < 20 && await watch.openApp(); i++) await sleep(250);
  same('...the app is closed', await watch.openApp(), '');
}

async function toTheEnd(watch) {
  let last, now = await watch.picture('end of the page');
  for (let i = 0; i < MOST_SWIPES && !(last && looksLike(now, last)); i++) {
    await watch.swipe(490, 330, 490, 130);
    await sleep(SETTLED_MS);
    last = now;
    now = await watch.picture('end of the page');
  }
}

let lengths;                                           // the page before any timer
const rings = (watch) => watch.printed().split(`[haptics] effect ${ALERT}\n`).length - 1;
// With the page of the ring there, when it rings.
async function hasRungAfter(watch, ms, wait_ms = RINGS_WITHIN_MS) {
  const before = rings(watch);
  await faults.moveClock(ms);
  for (let waited = 0; waited < wait_ms && rings(watch) === before; waited += 250) await sleep(250);
  if (rings(watch) === before) return false;
  await sleep(SETTLED_MS);
  return true;
}
const staysSilentAfter = async (watch, ms) => !await hasRungAfter(watch, ms, SILENT_FOR_MS);

async function ringsOverItsPage(watch) {
  await open(watch);
  lengths = await watch.picture('lengths');
  await tap(watch, ONE_MINUTE);
  checks.check('a preset starts at once', !looksLike(await watch.picture('running'), lengths), 'the page is as before');
  checks.check('...and does not ring before its end', await staysSilentAfter(watch, MINUTE_MS - 15000), 'rang');
  await tap(watch, PAUSE);
  checks.check('paused it does not ring', await staysSilentAfter(watch, 10 * MINUTE_MS), 'rang');
  await tap(watch, PAUSE);
  checks.check('it goes on and rings', await hasRungAfter(watch, 15000), 'silent');
  await tap(watch, STOP);
  checks.check('...and the lengths are below the ring page', looksLike(await watch.picture('after the ring'), lengths), 'something else');
  same('a preset is not saved', saved(), [5400, 302, 3910]);
}

async function countsSeveralAtOnce(watch) {
  await open(watch);
  await tap(watch, ONE_MINUTE);
  await tap(watch, SMALL);
  checks.check('a timer made small is above the lengths', !looksLike(await watch.picture('made small'), lengths), 'only the lengths');
  await tap(watch, THREE_MINUTES_BELOW_ONE_TIMER);
  await tap(watch, SMALL);
  await watch.picture('two at once');
  await close(watch);
  checks.check('the first of two rings', await hasRungAfter(watch, MINUTE_MS), 'silent');
  await tap(watch, STOP);
  checks.check('...then nothing until the second', await staysSilentAfter(watch, MINUTE_MS), 'rang');
  checks.check('...which rings too', await hasRungAfter(watch, MINUTE_MS), 'silent');
  await tap(watch, STOP);
}

async function goesOnWhileTheAppIsClosed(watch) {
  await open(watch);
  checks.check('a restart ends the timer', looksLike(await watch.picture('after a restart'), lengths), 'something else');
  await tap(watch, ONE_MINUTE);
  await close(watch);
  await open(watch);
  checks.check('...and opened again it shows the timer', !looksLike(await watch.picture('opened again'), lengths), 'the lengths');
  await close(watch);
  checks.check('it rings while the app is closed', await hasRungAfter(watch, MINUTE_MS), 'silent');
  await tap(watch, STOP);
  await open(watch);
  checks.check('...and the app shows the lengths afterwards', looksLike(await watch.picture('opened after the end'), lengths), 'something else');
}

async function savesTheRecentLengths(watch) {
  await open(watch);
  const startAndCancel = async (...taps) => {
    await toTheEnd(watch);
    for (const place of taps) await tap(watch, place);
    await tap(watch, CANCEL);
  };
  await startAndCancel(RECENT[2]);
  same('the third recent length is the first after its start', saved(), [3910, 5400, 302]);
  await startAndCancel(RECENT[1]);
  same('...so is the second', saved(), [5400, 3910, 302]);
  await startAndCancel(RECENT[0]);
  same('...and the first stays', saved(), [5400, 3910, 302]);
  await startAndCancel(CUSTOM, PLAY);
  same('the wheels begin at the newest', saved(), [5400, 3910, 302]);
  await toTheEnd(watch);
  await tap(watch, CUSTOM);
  await watch.swipe(400, 180, 400, 220);               // the wheel of the seconds
  await sleep(SETTLED_MS);
  await watch.picture('wheels');
  await tap(watch, PLAY);
  const [newest, ...others] = saved();
  checks.check('a fourth length is the first', newest > 5400 && newest < 5460, newest);
  same('...and the oldest is gone', others, [5400, 3910]);
  same('...and the card has the same', read(join(card, 'sim_sd/config/settings.json')).timer_recent, saved());
}

async function goesOnWithoutAFile(watch) {
  await open(watch);
  const before = saved();
  mkdirSync(refusal);
  await toTheEnd(watch);
  await tap(watch, RECENT[2]);
  await watch.picture('not saved');
  same('a length that cannot be saved is not in the file', saved(), before);
  checks.check('...and its timer runs', await hasRungAfter(watch, before[2] * 1000), 'silent');
  rmdirSync(refusal);
}

async function takesADamagedFile(watch) {
  await open(watch);
  await toTheEnd(watch);
  await watch.picture('damaged file');
  await tap(watch, RECENT[0]);                         // the only one that is a length
  same('of a damaged file the lengths that are none are left out', saved()[0], 302);
}

try {
  save([5400, 302, 3910]);
  await on(async (watch) => {
    await ringsOverItsPage(watch);
    await tap(watch, ONE_MINUTE);                      // runs when the simulator ends
  });
  await on(goesOnWhileTheAppIsClosed);
  await on(countsSeveralAtOnce);
  await on(savesTheRecentLengths);
  await on(goesOnWithoutAFile);
  save([86400, 302, -5]);
  await on(takesADamagedFile);
} finally {
  faults.end();
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
