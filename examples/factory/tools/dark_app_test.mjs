#!/usr/bin/env node
// The display goes dark over an open app after its timeout. What lights it again presses nothing, the app is told and
// goes on, and nothing that has to be seen stays in the dark. About ten minutes, half of them waiting: a scene can be
// run alone.
//
//   node tools/dark_app_test.mjs <simulator binary> <port> [<folder for pictures> [<scene>...]]
// Not in run_checks.sh: needs a simulator.
import { readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { DarkWatch, LEVEL_OF, SAVED_LEVEL, TIMEOUT_S } from './dark_watch.mjs';
import { Checks, looksLike, makeCard, sleep, withFreshWatch, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null, ...only] = process.argv.slice(2);
const SIM = { program, port, pictures };
const START_BUTTON = [323, 217];
const FACE_SLOT = [420, 338];                          // Settings
const FACE_SLOT_APP = 'Settings';
const WEB_DESKTOP_ROW = [250, 395], SET_UP_FROM_PHONE = [250, 357];
const NFC_CONNECT = [250, 267], NFC_CLOSE = [250, 348], ONLY_BUTTON = [250, 340];
const checks = new Checks();

const onFreshWatch = (work) => withFreshWatch(SIM, async (watch) => {
  await sleep(1500);
  await watch.wake();
  const dark = new DarkWatch(watch, checks);
  await dark.settings({ screen_timeout_s: TIMEOUT_S });
  await work(dark, watch);
});

async function touchesOverAStopwatch(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchRuns('started');
  await dark.expectDark('nobody touches the stopwatch');
  checks.check('dark: the simulator shows black', await dark.isBlack('dark stopwatch'), 'something is on the screen');

  for (const [name, touch] of [
    ['a tap on its button', () => watch.tap(...START_BUTTON)],
    ['a finger that stays on its button', () => watch.call('POST', '/api/input', { type: 'long', x: START_BUTTON[0], y: START_BUTTON[1] })],
    ['a back swipe', () => dark.backSwipe()],
  ]) {
    await dark.expectDark(`before ${name}`);
    await touch();
    await dark.expectFadedIn(name);
    await sleep(900);                                  // the finger is up again
    await dark.expectApp(name, 'Stopwatch');
    await dark.expectStopwatchRuns(name);
  }
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchStands('the next tap stops it');
  await dark.backSwipe();
  await sleep(1000);
  await dark.expectApp('the next back swipe', '');
}

async function lightFromTheDesktop(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  for (const [name, level, method, path, body] of [
    ['brightness in the settings', LEVEL_OF(40), 'PATCH', '/api/settings', { brightness: 40 }],
    ['brightness of the display', LEVEL_OF(50), 'POST', '/api/display', { brightness: 50 }],
    ['the display switched on', LEVEL_OF(40), 'POST', '/api/display', { on: true }],
    ['the wake button', LEVEL_OF(40), 'POST', '/api/input', { type: 'button', name: 'wake' }],
  ]) {
    await dark.expectDark(`before ${name}`);
    await watch.call(method, path, body);
    await dark.expectLitAtOnce(name, level);
    checks.check(`${name}: the picture is there`, !(await dark.isBlack(name)), 'the screen is black');
    await dark.expectStopwatchRuns(name);
  }
  await dark.expectDark('at the chosen level');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('the chosen level comes back with a touch', LEVEL_OF(40));

  await dark.expectDark('before a new timeout');
  await dark.settings({ screen_timeout_s: 0 });
  await dark.expectStaysDark('a new timeout alone');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('a touch after it', LEVEL_OF(40));
  await dark.expectStaysLit('a timeout of 0');
}

async function switchedOffByTheDesktop(dark, watch) {
  await dark.settings({ screen_timeout_s: 0 });
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.switchOff();
  await dark.expectDark('switched off over an app');
  await dark.expectStaysDark('switched off, with a timeout of 0');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('a touch after it was switched off');
  await dark.expectStopwatchRuns('a touch after it was switched off');
  await watch.call('POST', '/api/display', { on: false, brightness: 30 });
  await dark.expectLit('switched off with a brightness', LEVEL_OF(30));
  await dark.settings({ brightness: 60 });

  await dark.backSwipe();
  await sleep(1000);
  await dark.open('Music Eyes');
  await dark.switchOff();
  await dark.expectDark('switched off over an app that stays lit');
  await watch.tap(250, 200);
  await dark.expectLit('a touch over an app that stays lit');
}

async function darkFace(dark, watch) {
  for (const [name, goDark] of [['after the timeout', () => {}], ['switched off', dark.switchOff]]) {
    await goDark();
    await dark.expectDark(`face ${name}`);
    await watch.tap(...FACE_SLOT);
    await dark.expectLit(`face ${name}, a short tap on an app`);
    await sleep(700);
    await dark.expectApp(`face ${name}, a short tap on an app`, '');
  }
  await dark.tap(...FACE_SLOT);
  await dark.expectApp('the next tap', FACE_SLOT_APP);
}

async function whatHasToBeSeen(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.expectDark('before a message');
  await dark.notify('Rain soon');
  await dark.expectLitAtOnce('a message');
  checks.check('a message: it is on the screen', (await watch.resources()).message_open
    && !(await dark.isBlack('message')), 'the screen is black, or it is not open');
  await dark.expectStaysLit('until the message is answered');
  await dark.tap(...ONLY_BUTTON);
  await dark.expectDark('after the answer');

  await Promise.all([dark.notify('And hail'), watch.tap(5, 5), dark.settings({ brightness: 60 })]);
  await dark.expectLit('a message, a touch and the desktop at once');
  if ((await watch.resources()).message_open) await dark.tap(...ONLY_BUTTON);
  await dark.expectStopwatchRuns('a message, a touch and the desktop at once');

  await dark.expectDark('before the power menu');
  await watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
  await sleep(300);
  await dark.expectLitAtOnce('the power menu');
  await dark.expectStaysLit('while the power menu is open');
  await dark.backSwipe();
  await dark.expectDark('after the power menu');
  await dark.expectApp('after the power menu', 'Stopwatch');

  await dark.closeFromOutside();
  await dark.expectLit('the app is closed in the dark');
  await dark.expectApp('the app is closed in the dark', '');
  checks.check('the app is closed in the dark: the face is there', !(await dark.isBlack('closed in the dark')), 'black');
  await dark.expectDark('the face after that');
}

async function staysLit(dark, app, leave) {
  await dark.open(app);
  await dark.expectStaysLit(app);
  await leave();
  await sleep(1000);
  await dark.expectApp(`${app} is left`, '');
  await dark.expectDark(`${app} is left`);
  await dark.watch.wake();
}

async function startIsRefused(dark, app) {
  await dark.watch.call('POST', '/api/_dev/memory', { psram: 50_000 });
  await dark.watch.launch(app);
  await sleep(1000);
  await dark.expectApp(`no memory for ${app}`, '');
  await dark.watch.call('POST', '/api/_dev/memory', { psram: 4_000_000 });
  await dark.tap(...ONLY_BUTTON);                      // of the message that says so
  await dark.expectDark(`${app} was refused`);
  await dark.watch.wake();
}

async function appsThatStayLit(dark) {
  for (const app of ['QR Code', 'Music Eyes', 'Display Test']) {
    await staysLit(dark, app, dark.backSwipe);
    await startIsRefused(dark, app);
  }
  await staysLit(dark, 'QR Code', dark.closeFromOutside);   // the other two only end in their own back handler
}

// Back from a page that stays lit, and out of the app from there.
async function pageStaysLit(dark, app, row) {
  await dark.open(app);
  await dark.tap(...row);
  await dark.expectStaysLit(`a page of ${app}`);
  await dark.backSwipe();
  await dark.expectDark(`back from the page of ${app}`);
  await dark.expectApp(`back from the page of ${app}`, app);
  await dark.watch.wake();
  await dark.tap(...row);
  await dark.backSwipe();
  await sleep(1000);
  await dark.backSwipe();
  await sleep(1000);
  await dark.expectApp(`out of ${app}`, '');
  await dark.expectDark(`out of ${app}`);
  await dark.watch.wake();
}

async function pagesThatStayLit(dark, watch) {
  await pageStaysLit(dark, 'WiFi', SET_UP_FROM_PHONE);
  await pageStaysLit(dark, 'Settings', WEB_DESKTOP_ROW);

  await dark.open('Settings');
  await dark.tap(...WEB_DESKTOP_ROW);
  await dark.expectStaysLit('no browser yet');
  await watch.hearEvents();                            // now one is there
  await dark.expectDark('a browser has connected');
}

async function questionOfTheNfcReader(dark, watch) {
  await dark.open('Stopwatch');
  for (const [answer, button] of [['Close', NFC_CLOSE], ['Connect', NFC_CONNECT]]) {
    await dark.expectDark(`before a tag, ${answer}`);
    await watch.call('POST', '/api/_dev/nfc', { wifi: 'Home' });
    await dark.expectLitAtOnce(`a tag asks, ${answer}`);
    await dark.expectStaysLit(`until the answer ${answer}`);
    await dark.tap(...button);
    await dark.expectDark(`after ${answer}`);
  }
}

async function onWatchThatHas(changes, work) {
  const card = makeCard(), file = join(card, 'sim_flash/config/settings.json');
  writeFileSync(file, JSON.stringify({ ...JSON.parse(readFileSync(file, 'utf8')), ...changes }));
  try {
    await withWatchOn(card, SIM, async (watch) => {
      await sleep(1500);
      await work(new DarkWatch(watch, checks), watch);
    });
  } finally {
    rmSync(card, { recursive: true, force: true });
  }
}

// An alarm in the next minute, or the one after when that is too close.
async function alarmInTheDark() {
  const due = new Date(Date.now() + 80_000);
  const alarms = [{ flags: 3, hour: due.getHours(), minute: due.getMinutes(), days: 0 }];
  await onWatchThatHas({ alarms, screen_timeout_s: TIMEOUT_S }, async (dark) => {
    await dark.open('Stopwatch');
    await dark.expectDark('before the alarm');
    while (Date.now() < due.setSeconds(0, 0) - 1000) await sleep(500);
    checks.check('before the alarm: still dark', (await dark.display()).dark, 'it is lit');
    await sleep(3000);
    await dark.expectLitAtOnce('the alarm rings');
    checks.check('the alarm rings: its page is there', !(await dark.isBlack('alarm')), 'the screen is black');
    await dark.expectStaysLit('while it rings');
    await dark.expectApp('while it rings', 'Stopwatch');
  });
}

// Without a request for a minute the watch is on its own: the face goes to sleep, or to the page of the lock screen, but
// an app goes on. Whatever it shows then, the desktop can switch it off, and a touch brings it back as bright as it was.
async function watchOnItsOwn() {
  const ON_ITS_OWN_AFTER_S = 65, CLOCK = 1, DIM_CLOCK = 2, DIM = 1;
  const alone = () => sleep((ON_ITS_OWN_AFTER_S + 3) * 1000);

  await onWatchThatHas({ screen_timeout_s: TIMEOUT_S }, async (dark, watch) => {
    await dark.expectDark('face, a desktop is there');
    await alone();
    checks.check('it sleeps: black', await dark.isBlack('asleep'), 'something is on the screen');
    await watch.tap(...FACE_SLOT);
    await sleep(700);
    await dark.expectLit('a touch wakes it');
    await dark.expectApp('a touch wakes it', '');
    checks.check('a touch wakes it: the face is there', !(await dark.isBlack('woken')), 'the screen is black');

    await dark.open('Stopwatch');
    await dark.tap(...START_BUTTON);
    await alone();
    checks.check('an app: dark, not asleep', (await dark.display()).dark, 'it is asleep');
    await watch.tap(...START_BUTTON);
    await dark.expectFadedIn('a touch over the app');
    await dark.expectStopwatchRuns('a touch over the app');
  });
  for (const [name, mode, level] of [['clock', CLOCK, SAVED_LEVEL], ['dim clock', DIM_CLOCK, DIM]]) {
    await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: mode }, async (dark, watch) => {
      await watch.wake();
      const face = await watch.picture(`face before the ${name}`);
      await alone();
      await dark.expectLit(`the ${name}`, level);
      checks.check(`the ${name}: is there`, !looksLike(await watch.picture(name), face), 'it is still the face');
      await dark.switchOff();
      await dark.expectDark(`the ${name}, switched off`);
      await watch.tap(5, 200);
      await dark.expectLit(`a touch after the ${name}`);
      await dark.expectApp(`a touch after the ${name}`, '');
    });
  }
  await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: DIM_CLOCK }, async (dark, watch) => {
    await watch.wake();
    await alone();
    await watch.call('POST', '/api/display', { brightness: 50 });
    await dark.expectLit('a level for the dim clock', LEVEL_OF(50));
  });
}

const SCENES = { touchesOverAStopwatch, lightFromTheDesktop, switchedOffByTheDesktop, darkFace, whatHasToBeSeen,
  appsThatStayLit, pagesThatStayLit, questionOfTheNfcReader };
const RUNS = { ...Object.fromEntries(Object.entries(SCENES).map(([name, scene]) => [name, () => onFreshWatch(scene)])),
  alarmInTheDark, watchOnItsOwn };
for (const name of only.length ? only : Object.keys(RUNS)) {
  console.log(name);
  await (RUNS[name] ?? (() => Promise.reject(new Error('no such scene'))))()
    .catch((error) => checks.check(`${name} came to its end`, false, error.stack));
}
checks.exit();
