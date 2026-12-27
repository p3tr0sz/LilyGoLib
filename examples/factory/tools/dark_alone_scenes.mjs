// For dark_app_test.mjs: a watch without a desktop, which sleeps on its face. Each wait is longer than a minute.
import { DIM_CLOCK_LEVEL, DIMMEST_LEVEL, FACE_SLOT, FACE_SLOT_APP, LEVEL_OF, ONLY_BUTTON, SAVED_LEVEL, START_BUTTON,
  TIMEOUT_S } from './dark_watch.mjs';
import { looksLike, sleep } from './fresh_watch.mjs';

const ON_ITS_OWN_AFTER_S = 65;
const CLOCK = 1, DIM_CLOCK = 2;                        // of the lock screen
const alone = () => sleep((ON_ITS_OWN_AFTER_S + 3) * 1000);

// Without a request for a minute the watch is on its own: the face goes to sleep, or to the page of the lock screen, but
// an app goes on. Whatever it shows then, the desktop can switch it off, and a touch brings it back as bright as it was.
async function watchOnItsOwn(onWatchThatHas) {
  await onWatchThatHas({ screen_timeout_s: TIMEOUT_S }, async (dark, watch) => {
    await dark.expectDark('face, a desktop is there');
    await alone();
    dark.check('it sleeps: black', await dark.isBlack('asleep'), 'something is on the screen');
    await watch.tap(...FACE_SLOT);
    await sleep(700);
    await dark.expectLit('a touch wakes it');
    await dark.expectApp('a touch wakes it', '');
    dark.check('a touch wakes it: the face is there', !(await dark.isBlack('woken')), 'the screen is black');

    await dark.open('Stopwatch');
    await dark.tap(...START_BUTTON);
    await alone();
    dark.check('an app: dark, not asleep', (await dark.display()).dark, 'it is asleep');
    await watch.tap(...START_BUTTON);
    await dark.expectFadedIn('a touch over the app');
    await dark.expectStopwatchRuns('a touch over the app');
  });
  for (const [name, mode, level] of [['clock', CLOCK, SAVED_LEVEL], ['dim clock', DIM_CLOCK, DIM_CLOCK_LEVEL]]) {
    await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: mode }, async (dark, watch) => {
      await watch.wake();
      const face = await watch.picture(`face before the ${name}`);
      await alone();
      await dark.expectLit(`the ${name}`, level);
      dark.check(`the ${name}: is there`, !looksLike(await watch.picture(name), face), 'it is still the face');
      await dark.switchOff();
      await dark.expectDark(`the ${name}, switched off`);
      await watch.tap(5, 200);
      await dark.expectLit(`a touch after the ${name}`);
      await dark.expectApp(`a touch after the ${name}`, '');
      await sleep(700);
      await dark.tap(...FACE_SLOT);
      await dark.expectApp(`a touch after the ${name}: the face is there, the next one opens an app`, FACE_SLOT_APP);
    });
  }
  await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: DIM_CLOCK }, async (dark, watch) => {
    await watch.wake();
    await alone();
    await watch.call('POST', '/api/display', { brightness: 50 });
    await dark.expectLit('a level for the dim clock', LEVEL_OF(50));
    await sleep(700);
    await dark.tap(...FACE_SLOT);
    await dark.expectApp('a level for the dim clock ends it: the next tap opens an app', FACE_SLOT_APP);
  });
}

// What keeps the display lit keeps the watch awake too, and no longer than that.
async function sleepAfterAMessage(onWatchThatHas) {
  await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S }, async (dark, watch) => {
    await watch.wake();
    await dark.notify('Rain soon');
    await alone();
    await dark.expectLit('a message that nobody answers');
    await dark.tap(...ONLY_BUTTON);
    await alone();
    const { dark: isDark, backlight } = await dark.display();
    dark.check('one timeout after the answer: asleep', !isDark && backlight === 0, `dark ${isDark}, backlight ${backlight}`);
  });
}

// A display that the timeout or the desktop has put out stays out: no clock comes up by itself later.
async function desktopLeavesInTheDark(onWatchThatHas) {
  for (const [name, mode] of [['clock', CLOCK], ['dim clock', DIM_CLOCK]]) {
    await onWatchThatHas({ screen_timeout_s: TIMEOUT_S, watch_lock_mode: mode }, async (dark, watch) => {
      await dark.expectDark(`before the desktop leaves, ${name}`);
      await alone();
      dark.check(`the desktop has left: no ${name}`, (await dark.display()).backlight === 0 && await dark.isBlack(`no ${name}`), 'it is lit');
      await watch.tap(5, 200);
      await dark.expectLit(`the desktop has left, a touch, ${name}`);
    });
  }
}

async function levelWhileAsleep(onWatchThatHas) {
  await onWatchThatHas({ screen_timeout_s: TIMEOUT_S }, async (dark, watch) => {
    await alone();
    dark.check('before a level: asleep', await dark.isBlack('asleep before a level'), 'something is on the screen');
    await watch.call('POST', '/api/display', { brightness: 50 });
    await dark.expectLit('a level wakes it', LEVEL_OF(50));
    dark.check('a level wakes it: the face is there', !(await dark.isBlack('woken by a level')), 'the screen is black');
  });
}

// The dim clock is dimmer than any display that is lit. Whatever ends it lights at a level that can be read.
async function dimClockAtZero(onWatchThatHas) {
  await onWatchThatHas({ brightness: 0, screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: DIM_CLOCK }, async (dark, watch) => {
    await watch.wake();
    for (const [name, end] of [['a touch', () => watch.tap(250, 200)], ['the wake button', () => watch.wake()],
      ['a level of 0', () => watch.call('POST', '/api/display', { brightness: 0 })]]) {
      await alone();
      await dark.expectLit(`the dim clock before ${name}`, DIM_CLOCK_LEVEL);
      await end();
      await sleep(300);
      await dark.expectLit(`the dim clock ends with ${name}`, DIMMEST_LEVEL);
    }
  });
}

export const ALONE_SCENES = { watchOnItsOwn, sleepAfterAMessage, desktopLeavesInTheDark, levelWhileAsleep, dimClockAtZero };
