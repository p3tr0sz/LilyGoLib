#!/usr/bin/env node
// The app, services/storage/ and the web server together, on the simulator of the watch, with cards that have faults
// (SimulatedCard in services/storage/storage.h): mounting and testing step by step while the watch goes on hearing a finger,
// stopping a test, and a card that is taken out or a page that is left in the middle. Takes about a minute and a half.
//
//   node apps/sd-card/tests/sd_card_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { readdirSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const OPENS_MS = 1500, FOLLOWS_MS = 1700, SCROLLS_MS = 1500;
const MOUNT = [205, 270], TEST = [205, 300];           // the buttons; TEST at the page's end, "Stop" while it goes on
const SPEEDS = 4, TRY_MS = 600, SHORTER_THAN_A_SWIPE_MS = 300, BLOCK_MS = 25, BLOCKS = 2 * 64;
const WIDTH = 502, STATE_ROW_END = 137, BUTTON = [139, 230], EDGE = 236;     // the picture has no title bar
const LEAVES_IT_MS = 300;                              // more than one step takes, much less than the rest of them

const checks = new Checks();
const folder = makeCard();
const testFiles = () => readdirSync(join(folder, 'sim_sd')).filter((name) => name.startsWith('lilygo-speed-test')).join();
const lines = (picture, from, to) => picture.subarray(from * WIDTH * 2, to * WIDTH * 2);
const stateRow = (picture) => lines(picture, 0, STATE_ROW_END);                 // without the button, which glows after a tap
const belowButton = (picture) => lines(picture, EDGE, picture.length / WIDTH / 2);
const isEmpty = (picture) => {                       // each line of the button's place is as the one above it
  const place = lines(picture, ...BUTTON);
  return looksLike(place.subarray(WIDTH * 2), place.subarray(0, -WIDTH * 2));
};

const isMounted = async (watch) => (await (await watch.call('GET', '/api/sd')).json()).mounted;
const putIn = (watch, card = {}) => watch.call('POST', '/api/_dev/sd', { present: true, ...card });      // and mount it
const giveFaults = (watch, faults) => putIn(watch, { unseen: true, ...faults });                      // to the one that is in
const takeOut = (watch) => watch.call('POST', '/api/_dev/sd', { present: false });
const goBack = (watch) => watch.swipe(40, 250, 470, 250);

async function toTheEnd(watch) {
  for (let i = 0; i < 3; i++) {
    await watch.swipe(490, 380, 490, 130);
    await sleep(SCROLLS_MS);
  }
}

// The page opened over a card with these faults: mounted since before, or unmounted by a person when it still had none.
const onThePage = (card, work) => withWatchOn(folder, { program, port, pictures, environment: { TZ: 'UTC' } }, async (watch) => {
  await watch.wake();
  await putIn(watch);
  if (!card.mounted) await watch.call('POST', '/api/sd/unmount');
  await giveFaults(watch, card);
  await watch.launch('SD Card');
  await sleep(OPENS_MS);
  await work(watch);
  watch.mustRun();
});

function same(name, one, other) {
  checks.check(name, looksLike(one, other), 'the page looks different');
}

function changed(name, one, other) {
  checks.check(name, !looksLike(one, other), 'the page looks the same');
}

try {
  let noCard;
  await onThePage({ works_up_to_hz: 0, try_ms: TRY_MS }, async (watch) => {
    const notMounted = await watch.picture('not-mounted');
    checks.check('a mount begins with a button', !isEmpty(notMounted), 'there is none');
    await watch.tap(...MOUNT);
    await sleep(TRY_MS);
    const first = await watch.picture('mounting');
    changed('a mount is seen while it goes on', stateRow(first), stateRow(notMounted));
    checks.check('...with nothing in the place of its button', isEmpty(first), 'there is something');
    same('...and nothing below it has moved', belowButton(first), belowButton(notMounted));
    await watch.tap(...MOUNT);
    await sleep(TRY_MS);
    changed('...with the next speed', stateRow(await watch.picture('mounting-later')), stateRow(first));
    await sleep(SPEEDS * TRY_MS + FOLLOWS_MS);
    const failed = await watch.picture('mount-failed');
    changed('a card that does not answer is told of', stateRow(failed), stateRow(notMounted));
    same('...and nothing below it has moved', belowButton(failed), belowButton(notMounted));
    checks.check('...and it is not mounted', !(await isMounted(watch)), 'it is');
    await sleep(SPEEDS * TRY_MS);
    same('a tap where the button was has begun nothing', await watch.picture('mount-failed-later'), failed);
    await watch.tap(...MOUNT);
    await sleep(TRY_MS + LEAVES_IT_MS);
    await takeOut(watch);
    await sleep(TRY_MS + FOLLOWS_MS);
    noCard = await watch.picture('no-card');
    changed('a card that is taken out of a mount is gone', noCard, notMounted);
  });

  await onThePage({ works_up_to_hz: 1000000, try_ms: 50 }, async (watch) => {
    await watch.tap(...MOUNT);
    await sleep(SPEEDS * 100 + FOLLOWS_MS);
    checks.check('a slow card is mounted at the speed that it can', await isMounted(watch), 'it is not');
    const mounted = await watch.picture('mounted');
    await toTheEnd(watch);
    const notRun = await watch.picture('test-not-run');
    await giveFaults(watch, { block_ms: BLOCK_MS });
    await watch.tap(...TEST);
    await sleep(OPENS_MS);
    changed('a test is seen while it goes on', await watch.picture('testing'), notRun);
    checks.check('...with a file of its own on the card', testFiles() !== '', 'there is none');
    await watch.tap(...TEST);
    await sleep(LEAVES_IT_MS);
    checks.check('"Stop" takes the file away', testFiles() === '', testFiles());
    changed('...and is told of', await watch.picture('test-stopped'), notRun);
    await giveFaults(watch, { block_ms: 2 });
    await watch.tap(...TEST);
    await sleep(BLOCKS * 2 + 2 * FOLLOWS_MS);
    await watch.picture('test-done');
    checks.check('a test that is done leaves no file', testFiles() === '', testFiles());
    await takeOut(watch);
    await sleep(FOLLOWS_MS);
    same('a card that is taken out leaves a page without it, from its top', await watch.picture('no-card-any-more'), noCard);
    await putIn(watch, { works_up_to_hz: 1000000 });
    await sleep(FOLLOWS_MS);
    if (!(await isMounted(watch))) await watch.tap(...MOUNT);
    await sleep(FOLLOWS_MS);
    same('...and one that is put in again is as at first', await watch.picture('mounted-again'), mounted);
  });

  const ENDS = { 'full': { room_blocks: 20 }, 'read-failed': { can_be_read: false } };
  const seen = [];
  for (const [name, fault] of Object.entries(ENDS)) {
    await onThePage({ mounted: true, ...fault }, async (watch) => {
      await toTheEnd(watch);
      await watch.tap(...TEST);
      await sleep(FOLLOWS_MS);
      seen.push(await watch.picture(name));
      checks.check(`${name}: the test leaves no file`, testFiles() === '', testFiles());
    });
  }
  changed('a full card and one that cannot be read are told of in other words', ...seen);

  await onThePage({ mounted: true, block_ms: BLOCK_MS }, async (watch) => {
    await toTheEnd(watch);
    await watch.tap(...TEST);
    await sleep(OPENS_MS);
    await goBack(watch);
    await sleep(OPENS_MS);
    checks.check('a page that is left in the middle of a test is closed', !(await watch.openApp()), await watch.openApp());
    checks.check('...and its file is gone', testFiles() === '', testFiles());
    await watch.launch('SD Card');
    await sleep(OPENS_MS);
    await toTheEnd(watch);
    await watch.tap(...TEST);
    await sleep(OPENS_MS);
    await takeOut(watch);
    await sleep(FOLLOWS_MS);
    same('a card that is taken out of a test is gone', await watch.picture('taken-out-of-a-test'), noCard);
  });
  // The file of that test went with the card, as far as the watch knows; the folder of the simulator still has it.

  await onThePage({ works_up_to_hz: 0, try_ms: SHORTER_THAN_A_SWIPE_MS }, async (watch) => {
    await watch.tap(...MOUNT);
    await sleep(SHORTER_THAN_A_SWIPE_MS);
    await goBack(watch);
    await sleep(OPENS_MS);
    checks.check('a page that is left in the middle of a mount is closed', !(await watch.openApp()), await watch.openApp());
    checks.check('...with nothing mounted behind the back of the person', !(await isMounted(watch)), 'it is');
    await giveFaults(watch, {});
    await watch.call('POST', '/api/sd/mount');
    checks.check('...and the desktop can mount then', await isMounted(watch), 'it cannot');
  });
} finally {
  rmSync(folder, { recursive: true, force: true });
}
checks.exit();
