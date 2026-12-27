#!/usr/bin/env node
// The display goes dark over an open app after its timeout. What lights it again presses nothing, the app is told and
// goes on, and nothing that has to be seen stays in the dark. About four minutes.
//
//   node tools/dark_app_test.mjs <simulator binary> <port> [<folder for pictures> [<scene>...]]
// Not in run_checks.sh: needs a simulator.
import { readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { DarkWatch, LEVEL_OF, SAVED_LEVEL, TIMEOUT_S } from './dark_watch.mjs';
import { Checks, makeCard, sleep, withFreshWatch, withWatchOn } from './fresh_watch.mjs';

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
    await dark.expectLit(name);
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
    await dark.expectLit(name, level);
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
  await dark.expectLit('a message');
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
  await dark.expectLit('the power menu');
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
    await dark.expectLit(`a tag asks, ${answer}`);
    await dark.expectStaysLit(`until the answer ${answer}`);
    await dark.tap(...button);
    await dark.expectDark(`after ${answer}`);
  }
}

// An alarm in the next minute, or the one after when that is too close.
async function alarmInTheDark() {
  const card = makeCard(), file = join(card, 'sim_flash/config/settings.json');
  const due = new Date(Date.now() + 80_000);
  const settings = JSON.parse(readFileSync(file, 'utf8'));
  settings.alarms = [{ flags: 3, hour: due.getHours(), minute: due.getMinutes(), days: 0 }];
  settings.screen_timeout_s = TIMEOUT_S;
  writeFileSync(file, JSON.stringify(settings));
  try {
    await withWatchOn(card, SIM, async (watch) => {
      const dark = new DarkWatch(watch, checks);
      await sleep(1500);
      await dark.open('Stopwatch');
      await dark.expectDark('before the alarm');
      while (Date.now() < due.setSeconds(0, 0) - 1000) await sleep(500);
      checks.check('before the alarm: still dark', (await dark.display()).dark, 'it is lit');
      await sleep(3000);
      await dark.expectLit('the alarm rings');
      checks.check('the alarm rings: its page is there', !(await dark.isBlack('alarm')), 'the screen is black');
      await dark.expectStaysLit('while it rings');
      await dark.expectApp('while it rings', 'Stopwatch');
    });
  } finally {
    rmSync(card, { recursive: true, force: true });
  }
}

const SCENES = { touchesOverAStopwatch, lightFromTheDesktop, switchedOffByTheDesktop, darkFace, whatHasToBeSeen,
  appsThatStayLit, pagesThatStayLit, questionOfTheNfcReader };
const RUNS = { ...Object.fromEntries(Object.entries(SCENES).map(([name, scene]) => [name, () => onFreshWatch(scene)])),
  alarmInTheDark };
for (const name of only.length ? only : Object.keys(RUNS)) {
  console.log(name);
  await (RUNS[name] ?? (() => Promise.reject(new Error('no such scene'))))()
    .catch((error) => checks.check(`${name} came to its end`, false, error.stack));
}
checks.exit();
