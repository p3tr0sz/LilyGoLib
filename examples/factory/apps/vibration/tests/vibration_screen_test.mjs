#!/usr/bin/env node
// The app, services/haptics/ and settings.json together, on the simulator of the watch: what vibrates when, what is
// saved and still there after a restart, also with vibration off or a file that cannot be written; back leaves the page
// of the effect before the app, and the simulator quits with that page open.
//
//   node apps/vibration/tests/vibration_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdirSync, readFileSync, rmdirSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const FAILURE = 12, ALERT = 15;                        // effects that nobody chooses (services/haptics/)
const SETTLED_MS = 1500;
const TOAST_GONE_MS = 2500;
const DISPLAY_OFF_S = 5;
const QUITS_WITHIN_MS = 10000;
const ROUNDS = 20;
const ROW = [250, 150], PLAY = [250, 240];
const PLUS = [430, 182], BAR = [300, 322];             // on the page of the effect
const SETTINGS_ROW = [250, 330], SETTINGS_SWITCH = [440, 110];

const checks = new Checks();
const card = makeCard();
const settingsFile = join(card, 'sim_flash/config/settings.json');
const refusal = `${settingsFile}.tmp`;                 // a folder of this name, and the file cannot be written

const on = (work) => withWatchOn(card, { program, port, pictures }, work);
const back = (watch) => watch.swipe(40, 220, 470, 220);
const notify = (watch, level) => watch.call('POST', '/api/notify', { title: 'Hello', level, vibrate: true });
const played = (watch) => [...watch.printed().matchAll(/^\[haptics\] effect (\d+)$/gm)].map((line) => +line[1]);
const saved = () => {
  const { haptic_effect: effect, haptics: isOn } = JSON.parse(readFileSync(settingsFile, 'utf8'));
  return { effect, isOn };
};

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

async function playedBy(watch, act) {
  const before = played(watch).length;
  await act();
  await sleep(SETTLED_MS);
  return played(watch).slice(before);
}

async function open(watch, app) {
  await watch.launch(app);
  await sleep(SETTLED_MS);
}

async function tap(watch, place) {
  await watch.tap(...place);
  await sleep(SETTLED_MS);
}

async function isOpen(watch, expected) {
  let app;
  for (let i = 0; i < 20 && (app = await watch.openApp()) !== expected; i++) await sleep(250);
  return app === expected;
}

async function choosesAnEffect(watch) {
  await open(watch, 'Vibration');
  same('Play plays the default', await playedBy(watch, () => watch.tap(...PLAY)), [1]);
  await tap(watch, ROW);
  const byBar = await playedBy(watch, () => watch.tap(...BAR));
  checks.check('a tap on the bar takes another effect', byBar[0] > 1 && byBar[0] <= 117, byBar);
  same('...which is felt once, when the finger lifts, and saved', byBar, [saved().effect]);
  const byPlus = await playedBy(watch, () => watch.tap(...PLUS));
  checks.check('plus takes a higher one', byPlus[0] > byBar[0], byPlus);
  same('...which is felt once and saved', byPlus, [saved().effect]);
}

async function goesOnWithAnEffectThatIsNotSaved(watch) {
  const before = saved().effect;
  mkdirSync(refusal);
  const quiet = await watch.picture('saved');
  await watch.tap(...PLUS);
  await sleep(500);
  const told = await watch.picture('not saved');
  await sleep(TOAST_GONE_MS);
  const after = await watch.picture('not saved, a little later');
  rmdirSync(refusal);
  const unsaved = played(watch).at(-1);
  checks.check('an effect that cannot be saved is used', unsaved > before, unsaved);
  same('...and is not in the file', saved().effect, before);
  checks.check('...and a message says so', !looksLike(told, after) && !looksLike(told, quiet), 'the screen shows none');
  await watch.call('PATCH', '/api/settings', { theme: 1 });
  await sleep(500);
  same('...and is written with the next other setting', saved().effect, unsaved);
}

async function onlyTapsHaveTheChosenEffect(watch) {
  const { effect } = saved();
  same('a notice "info" is a tap', await playedBy(watch, () => notify(watch, 'info')), [effect]);
  same('"warn" is a failure', await playedBy(watch, () => notify(watch, 'warn')), [FAILURE]);
  same('"alert" is an alert', await playedBy(watch, () => notify(watch, 'alert')), [ALERT]);
  same('...after which a tap is still the chosen one', await playedBy(watch, () => notify(watch, 'info')), [effect]);
}

// Known: the row's own tap comes before the value changes, so switching off still vibrates once.
async function isSwitchedOffInSettings(watch) {
  const { effect } = saved();
  await open(watch, 'Settings');
  await watch.swipe(250, 230, 250, 100);
  await sleep(SETTLED_MS);
  await tap(watch, SETTINGS_ROW);
  await watch.picture('settings vibration');
  const turn = () => watch.tap(...SETTINGS_SWITCH);
  same('switching off vibrates once more', await playedBy(watch, turn), [effect]);
  same('...and is saved, the effect stays', saved(), { effect, isOn: false });
  same('switching on vibrates', await playedBy(watch, turn), [effect]);
  same('...and is saved', saved(), { effect, isOn: true });
  await playedBy(watch, turn);
  same('off: "info" is silent', await playedBy(watch, () => notify(watch, 'info')), []);
  same('off: "warn" is silent', await playedBy(watch, () => notify(watch, 'warn')), []);
  same('off: "alert" vibrates', await playedBy(watch, () => notify(watch, 'alert')), [ALERT]);
}

async function playsAlthoughOff(watch) {
  await open(watch, 'Vibration');
  same('off after a restart: Play plays the chosen effect', await playedBy(watch, () => watch.tap(...PLAY)), [saved().effect]);
  same('...and "info" is silent', await playedBy(watch, () => notify(watch, 'info')), []);
}

async function closesPageByPage(watch) {
  await open(watch, 'Vibration');
  const first = await watch.picture('opened');
  await tap(watch, ROW);
  checks.check('the row opens the page of the effect', !looksLike(await watch.picture('effect'), first), 'the screen is as before');
  await back(watch);
  await sleep(SETTLED_MS);
  checks.check('back closes that page, not the app', await isOpen(watch, 'Vibration'), await watch.openApp());
  checks.check('...and shows the app again', looksLike(await watch.picture('after effect'), first), 'the screen is another one');
  await back(watch);
  checks.check('the next back closes the app', await isOpen(watch, ''), await watch.openApp());
}

async function closesManyTimes(watch) {
  const timers = async () => (await (await watch.call('GET', '/api/_dev/sample')).json()).timers;
  await sleep(SETTLED_MS);
  const before = await timers();
  let failed = 0;
  for (let round = 0; round < ROUNDS; round++) {
    await watch.launch('Vibration');
    if (!await isOpen(watch, 'Vibration')) failed++;
    await sleep(700);
    await back(watch);
    if (!await isOpen(watch, '')) failed++;
  }
  await sleep(SETTLED_MS);
  const after = await timers();
  checks.check(`opens and closes ${ROUNDS} times`, failed === 0, `${failed} times it did not`);
  checks.check('...and leaves no timer behind', after <= before, `${before} before, ${after} after`);
}

// The last one on its watch.
async function quitsOnThePageOfTheEffect(watch) {
  await open(watch, 'Vibration');
  await tap(watch, ROW);
  const ended = new Promise((done) => watch.sim.once('exit', (code, signal) => done(signal ?? code)));
  watch.sim.kill('SIGTERM');
  const how = await Promise.race([ended, sleep(QUITS_WITHIN_MS).then(() => 'it still runs')]);
  checks.check('quits cleanly on the page of the effect', how === 0, how);
}

async function alertWakesTheWatch(watch) {
  await watch.call('PATCH', '/api/settings', { screen_timeout_s: DISPLAY_OFF_S });
  await sleep(14000);
  same('display off: an alert wakes the watch first and vibrates', await playedBy(watch, () => notify(watch, 'alert')), [ALERT]);
}

try {
  await on(async (watch) => {
    await choosesAnEffect(watch);
    await goesOnWithAnEffectThatIsNotSaved(watch);
    await onlyTapsHaveTheChosenEffect(watch);
  });
  const { effect } = saved();
  await on(async (watch) => same('the effect is there after a restart', await playedBy(watch, () => notify(watch, 'info')), [effect]));
  await on(isSwitchedOffInSettings);                   // a watch of its own: the notices cover the screen
  await on(playsAlthoughOff);
  await on(async (watch) => {
    await closesPageByPage(watch);
    await closesManyTimes(watch);
    await quitsOnThePageOfTheEffect(watch);
  });
  await on(alertWakesTheWatch);
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
