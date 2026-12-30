#!/usr/bin/env node
// Arranging the app list: a row lifted by its handle is always put down again, also when the finger
// makes a back swipe that is too short; dragging it still moves it, also when the finger
// goes a little to the right first, but not when the display goes dark under it.
//
//   node tools/app_list_drag_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { Checks, looksLike, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SETTLED_MS = 1500;
const HANDLE_X = 390;
const ROWS_Y = [140, 262];                             // Stopwatch and Timer, with the list at its top
const BELOW_THEM = 330;                                // over Alarm, and above where the list scrolls by itself
const MOST_OF_A_SWIPE_MS = 280;                        // of 350: the row has moved
const PAST_IT = 30;                                    // a row moves once it passes the middle of the next
const checks = new Checks();

// The list, its category Clock, "Arrange apps". Returns the picture once each
// row was lifted and put down: that scrolls the list to its top and changes the row's shade.
async function arrangeClockApps(watch) {
  const settled = async (touch) => { await touch; await sleep(SETTLED_MS); };
  await settled(watch.swipe(250, 380, 250, 40));       // the face -> the categories
  await settled(watch.swipe(250, 380, 250, 100));
  await settled(watch.tap(250, 172));
  await settled(watch.swipe(250, 380, 250, 30));
  const without = await watch.picture('category');
  await settled(watch.tap(250, 340));
  const handles = await watch.picture('handles');
  checks.check('the handles are shown', !looksLike(handles, without), 'nothing changed');
  await settled(watch.swipe(250, 150, 250, 380));
  for (const y of ROWS_Y) await settled(watch.tap(HANDLE_X, y));
  return watch.picture('before');
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  const before = await arrangeClockApps(watch);
  const drag = async (name, y, x2, y2) => {
    await watch.swipe(HANDLE_X, y, x2, y2);
    await sleep(SETTLED_MS);
    return watch.picture(name);
  };

  const swiped = await drag('swiped', ROWS_Y[0], HANDLE_X + 65, ROWS_Y[0]);
  checks.check('a short back swipe from the handle puts the row down', looksLike(swiped, before), 'the screen changed');

  // The back swipe takes such a finger, and the row follows it all the same.
  for (const right of [12, 25]) {
    await watch.call('POST', '/api/_dev/swipe', { x: HANDLE_X, y: ROWS_Y[0], via_x: HANDLE_X + right, via_y: ROWS_Y[0] + 4,
      x2: HANDLE_X + right, y2: ROWS_Y[1] + PAST_IT });
    await sleep(SETTLED_MS);
    checks.check(`a drag that starts ${right} px to the right moves the row`, !looksLike(await watch.picture(`right ${right}`), before), 'it went back');
    checks.check('...and can be undone', looksLike(await drag('undone', ROWS_Y[1], HANDLE_X, ROWS_Y[0] - PAST_IT), before), 'the screen is not as before');
  }

  await watch.swipe(HANDLE_X, ROWS_Y[0], HANDLE_X, BELOW_THEM);
  await sleep(MOST_OF_A_SWIPE_MS);
  await watch.call('POST', '/api/display', { on: false });
  await sleep(SETTLED_MS);
  await watch.wake();
  await sleep(SETTLED_MS);
  checks.check('a row half dragged when the display goes dark is put back', looksLike(await watch.picture('cut off'), before), 'the order is another one');

  const moved = await drag('moved', ROWS_Y[0], HANDLE_X, ROWS_Y[1] + PAST_IT);
  checks.check('dragging the handle moves the row', !looksLike(moved, before), 'nothing changed');
  const back = await drag('moved back', ROWS_Y[1], HANDLE_X, ROWS_Y[0] - PAST_IT);
  checks.check('dragging it back restores the order', looksLike(back, before), 'the screen is not as before');
});
checks.exit();
