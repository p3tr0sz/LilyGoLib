// For dark_app_test.mjs: brightness 0 is the dimmest level at which the display can still be read, whoever asks for it and
// whenever. Only a display that is dark presses nothing, so one that is lit but black would let touches act unseen.
import { DIMMEST_LEVEL, FACE_SLOT, FACE_SLOT_APP, TIMEOUT_S } from './dark_watch.mjs';
import { sleep } from './fresh_watch.mjs';

const SLIDER_Y = 130;
const ASLEEP_AFTER_MS = 68_000;                        // without a request from the desktop
const savedPercent = async (watch) => (await (await watch.call('GET', '/api/settings')).json()).brightness;

async function zeroFromTheDesktop(dark, watch) {
  for (const [name, method, path] of [['display', 'POST', '/api/display'], ['settings', 'PATCH', '/api/settings']]) {
    await watch.wake();
    await watch.call(method, path, { brightness: 0 });
    await dark.expectLit(`0 of the ${name}, on the face`, DIMMEST_LEVEL);
    await dark.tap(...FACE_SLOT);
    await dark.expectApp(`0 of the ${name}, a tap acts`, FACE_SLOT_APP);
    await dark.expectDark(`0 of the ${name}, over an app`);
    await watch.call(method, path, { brightness: 0 });
    await dark.expectLitAtOnce(`0 of the ${name}, over a dark app`, DIMMEST_LEVEL);
    await dark.expectDark(`0 of the ${name}, after the timeout`);
    await watch.tap(5, 5);
    await dark.expectLit(`0 of the ${name}, a touch`, DIMMEST_LEVEL);
    await dark.settings({ brightness: 60 });
    await dark.backSwipe();
    await sleep(1000);
  }
  await dark.settings({ brightness: 0 });
  dark.check('0 of the settings: it is saved as 0 %', await savedPercent(watch) === 0, await savedPercent(watch));
  await dark.switchOff();
  await dark.expectDark('switched off at 0');
  await watch.call('POST', '/api/display', { on: true });
  await dark.expectLitAtOnce('switched on at 0', DIMMEST_LEVEL);
}

async function zeroOfTheShade(dark, watch) {
  await watch.swipe(250, 60, 250, 380);
  await sleep(1200);
  await watch.swipe(300, SLIDER_Y, 5, SLIDER_Y);
  await sleep(700);
  await dark.expectLit('the slider at its left end', DIMMEST_LEVEL);
  dark.check('the slider at its left end: 0 % is saved', await savedPercent(watch) === 0, await savedPercent(watch));
  await dark.expectDark('the slider at its left end, after the timeout');
  await watch.tap(5, 5);
  await dark.expectLit('the slider at its left end, a touch', DIMMEST_LEVEL);
}

// Older programs saved 0 for a black display.
async function zeroFromBefore(onWatchThatHas) {
  await onWatchThatHas({ brightness: 0, screen_timeout_s: TIMEOUT_S }, async (dark, watch) => {
    await watch.wake();
    await dark.expectLit('started with a saved 0', DIMMEST_LEVEL);
    dark.check('started with a saved 0: it is 0 %', await savedPercent(watch) === 0, await savedPercent(watch));
    await dark.expectDark('started with a saved 0, after the timeout');
    await watch.tap(5, 5);
    await dark.expectLit('started with a saved 0, a touch', DIMMEST_LEVEL);
  });
}

async function zeroThenAsleep(onWatchThatHas) {
  await onWatchThatHas({ screen_timeout_s: 66 }, async (dark, watch) => {
    await watch.wake();
    await watch.call('POST', '/api/display', { brightness: 0 });
    await sleep(ASLEEP_AFTER_MS);
    dark.check('asleep at 0: black', await dark.isBlack('asleep at 0'), 'something is on the screen');
    await watch.tap(5, 5);
    await dark.expectLit('asleep at 0, a touch', DIMMEST_LEVEL);
  });
}

export const LEVEL_SCENES = { zeroFromTheDesktop, zeroOfTheShade };
export const LEVEL_SCENES_WITH_SETTINGS = { zeroFromBefore, zeroThenAsleep };
