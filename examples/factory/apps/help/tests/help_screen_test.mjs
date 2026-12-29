#!/usr/bin/env node
// Help over the real list of apps, on the simulator of the watch: a finger scrolls from the first card to the last, back
// closes it, and with no room for a card it stays open and says so. Takes about a minute and a half. With a folder it leaves
// a picture of every part of the list.
//
//   node apps/help/tests/help_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const DO_NOT_SHOW_AGAIN = [250, 334];                  // under the hint of the first start
const BACK = [40, 220, 470, 220];
const ROOM_FOR_A_CARD = 32 * 1024;                     // UI_ROOM_FOR_PART of ui_kit/try_build.h
const STANDS_MS = 6000, OPENS_MS = 1500, RESTS_MS = 400, SETTLES_MS = 2200;
const FEWEST_PARTS = 8, MOST_PARTS = 60;               // about 40 apps, of which three fit on the screen

const checks = new Checks();
const faults = new SimulatorFaults();                  // its clock stands, so that two pictures can be the same

// The finger rests before it is lifted, so the list does not go on by itself.
async function scrollDown(watch) {
  await watch.bentSwipe([250, 370], [250, 110], RESTS_MS, [250, 110]);
  await sleep(SETTLES_MS);
}

async function open(watch) {
  await watch.launch('Help');
  await sleep(OPENS_MS);
}

async function back(watch) {
  await watch.swipe(...BACK);
  await sleep(OPENS_MS);
  return watch.openApp();
}

try {
  await withFreshWatch({ program, port, pictures }, async (watch) => {
    await sleep(STANDS_MS);
    await watch.tap(...DO_NOT_SHOW_AGAIN);
    await sleep(OPENS_MS);

    await open(watch);
    const top = await watch.picture('part-0');
    let shown = top, parts = 1;
    for (; parts < MOST_PARTS; parts++) {
      await scrollDown(watch);
      const next = await watch.picture(`part-${parts}`);
      if (looksLike(shown, next)) break;
      shown = next;
    }
    checks.check('a finger scrolls through the whole list to its end', parts >= FEWEST_PARTS && parts < MOST_PARTS, `${parts} parts`);
    checks.check('back closes it', (await back(watch)) === '', 'it is still open');

    faults.refuseBlocksOf(ROOM_FOR_A_CARD);
    await open(watch).finally(() => faults.refuseNothing());
    checks.check('without room for a card it is open all the same', (await watch.openApp()) === 'Help', 'it is not');
    const refused = await watch.picture('without-memory');
    checks.check('...and does not look as if all were there', !looksLike(top, refused), 'it looks the same');
    await scrollDown(watch);
    checks.check('...and has nothing below', looksLike(refused, await watch.picture('without-memory-below')), 'something moved');
    checks.check('...and back closes it', (await back(watch)) === '', 'it is still open');

    await open(watch);
    checks.check('opened again with memory it begins at the first app', looksLike(top, await watch.picture('again')), 'it looks different');
    checks.check('...and closes', (await back(watch)) === '', 'it is still open');
    watch.mustRun();
  });
} finally {
  faults.end();
}
checks.exit();
