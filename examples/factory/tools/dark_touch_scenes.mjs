// For dark_app_test.mjs: a dark display, and what lights it again. That presses nothing.
import { FACE_SLOT, FACE_SLOT_APP, LEVEL_OF, START_BUTTON } from './dark_watch.mjs';
import { sleep } from './fresh_watch.mjs';

async function touchesOverAStopwatch(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchRuns('started');
  await dark.expectDark('nobody touches the stopwatch');
  dark.check('dark: the simulator shows black', await dark.isBlack('dark stopwatch'), 'something is on the screen');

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
    dark.check(`${name}: the picture is there`, !(await dark.isBlack(name)), 'the screen is black');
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

export const TOUCH_SCENES = { touchesOverAStopwatch, lightFromTheDesktop, switchedOffByTheDesktop, darkFace };
