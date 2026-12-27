// For dark_app_test.mjs: a watch without a desktop, which sleeps on its face. Each wait is longer than a minute.
import { DIMMEST_LEVEL, FACE_SLOT, LEVEL_OF, SAVED_LEVEL, START_BUTTON, TIMEOUT_S } from './dark_watch.mjs';
import { looksLike, sleep } from './fresh_watch.mjs';

// Without a request for a minute the watch is on its own: the face goes to sleep, or to the page of the lock screen, but
// an app goes on. Whatever it shows then, the desktop can switch it off, and a touch brings it back as bright as it was.
async function watchOnItsOwn(onWatchThatHas) {
  const ON_ITS_OWN_AFTER_S = 65, CLOCK = 1, DIM_CLOCK = 2;
  const alone = () => sleep((ON_ITS_OWN_AFTER_S + 3) * 1000);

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
  for (const [name, mode, level] of [['clock', CLOCK, SAVED_LEVEL], ['dim clock', DIM_CLOCK, DIMMEST_LEVEL]]) {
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
    });
  }
  await onWatchThatHas({ screen_timeout_s: ON_ITS_OWN_AFTER_S, watch_lock_mode: DIM_CLOCK }, async (dark, watch) => {
    await watch.wake();
    await alone();
    await watch.call('POST', '/api/display', { brightness: 50 });
    await dark.expectLit('a level for the dim clock', LEVEL_OF(50));
  });
}

export const ALONE_SCENES = { watchOnItsOwn };
