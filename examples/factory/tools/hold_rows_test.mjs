#!/usr/bin/env node
// Rows that need press-and-hold (Power: "Power off" and "Restart") act only while a finger holds
// them: not after a back swipe of any length that started on them, nor during a slow one or a slow drag
// within the row, nor when the UI stands still during a swipe, but still after a real hold and after the long press of
// the desktop. The simulator cannot power off or restart, so the action is seen by its last screen ("Restarting...").
//
//   node tools/hold_rows_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdtempSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Checks, looksLike, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SIM = { program, port, pictures };

const ROWS = [{ name: 'Power off', y: 110 }, { name: 'Restart', y: 310 }];
const SWIPE_START_X = 33;
const TOO_SHORT = [8, 20, 45, 77];                     // a back swipe needs 80 px
const LONG_ENOUGH = [90, 200, 420];
const TRIES = 3;
const HOLD_IS_OVER_MS = 1500;                          // 0.8 s after the press, with room
const HINT_IS_GONE_MS = 2200;
const SLOW_MS = 1500;                                  // the finger is down for almost twice as long as a hold needs
const STANDSTILL_MS = 1200;
const RESTS_MS = 500, MIDDLE_OF_REST_MS = 200;         // too short for a hold, and in it the UI stands still

const checks = new Checks();
const swipeOver = (watch, row, length) => watch.swipe(SWIPE_START_X, row.y, SWIPE_START_X + length, row.y);
const slowSwipeOver = (watch, row, length) => watch.bentSwipe([SWIPE_START_X, row.y], [SWIPE_START_X + length / 2, row.y], SLOW_MS,
  [SWIPE_START_X + length, row.y]);

async function openPower(watch) {
  await watch.launch('Power');
  await sleep(1500);
  return watch.picture('Power');
}

// It fails now and then on a busy computer (docs/app-platform-status.md, known problems), so it keeps what is there.
async function keepPicture(watch) {
  watch.pictures ??= mkdtempSync(join(tmpdir(), 'hold_rows.'));
  await watch.picture('changed');
  return join(watch.pictures, 'changed.png');
}

// Returns the screen the action ends with.
const realHold = (row) => withFreshWatch(SIM, async (watch) => {
  const before = await openPower(watch);
  await watch.tap(200, row.y);
  await sleep(500);
  checks.check(`${row.name}: a tap shows the hint`, !looksLike(await watch.picture(`${row.name} tap`), before),
    'nothing changed');
  await sleep(HINT_IS_GONE_MS);
  checks.check(`${row.name}: a tap does nothing else`, looksLike(await watch.picture(`${row.name} after tap`), before),
    'the screen changed');

  await swipeOver(watch, row, 45);
  await sleep(HOLD_IS_OVER_MS);
  const isReady = looksLike(await watch.picture(`${row.name} ready`), before);
  checks.check(`${row.name}: ready for a hold after a swipe`, isReady, isReady || `the screen changed: ${await keepPicture(watch)}`);
  await watch.hold(200, row.y);
  await sleep(HINT_IS_GONE_MS);                         // which a hold cut short would show
  const acted = await watch.picture(`${row.name} held`);
  checks.check(`${row.name}: a real hold acts`, !looksLike(acted, before), 'the screen is as before');
  return acted;
});

const backSwipe = (row, length, acted, { slow }) => withFreshWatch(SIM, async (watch) => {
  const name = `${row.name}: a ${slow ? 'slow ' : ''}swipe of ${length} px`;
  const before = await openPower(watch);
  await (slow ? slowSwipeOver : swipeOver)(watch, row, length);
  if (slow) await sleep(SLOW_MS);
  await sleep(HOLD_IS_OVER_MS);
  const hasActed = looksLike(await watch.picture(name), acted);
  if (TOO_SHORT.includes(length)) {
    await sleep(HINT_IS_GONE_MS);                       // up to 10 px it is a tap
    const isAsBefore = looksLike(await watch.picture(`${name} later`), before);
    return [
      [`${name} does not act`, !hasActed, 'it acted, and nobody held the row'],
      [`${name} leaves the page as it was`, isAsBefore, 'the screen changed'],
    ];
  }
  return [
    [`${name} does not act`, !hasActed, 'it acted, and nobody held the row'],
    [`${name} goes back`, (await watch.openApp()) !== 'Power', 'Power is still open'],
  ];
});

// On a busy computer the simulator can be so slow that a swipe of up to 20 px takes as long as a hold, and then it is one,
// and a longer one may not go back. A row that takes swipes for holds does it every time, so one good try is enough.
async function checkBackSwipe(row, length, acted, { slow }) {
  let results;
  for (let i = 0; i < TRIES; i++) {
    results = await backSwipe(row, length, acted, { slow });
    if (results.every(([, ok]) => ok)) break;
  }
  for (const result of results) checks.check(...result);
}

// Too steep for a back swipe and too short to scroll, from one corner of the row towards the other.
const slopingDrag = (row, acted) => withFreshWatch(SIM, async (watch) => {
  const name = `${row.name}: a slow sloping drag`;
  const before = await openPower(watch);
  await watch.bentSwipe([SWIPE_START_X, row.y - 25], [SWIPE_START_X + 30, row.y - 2], SLOW_MS, [SWIPE_START_X + 60, row.y + 20]);
  await sleep(SLOW_MS + HOLD_IS_OVER_MS);
  checks.check(`${name} does not act`, !looksLike(await watch.picture(name), acted), 'it acted, and nobody held the row');
  await sleep(HINT_IS_GONE_MS);
  checks.check(`${name} leaves the page as it was`, looksLike(await watch.picture(`${name} later`), before),
    'the screen changed');
});

// A back swipe that has only just begun when the UI stands still: from 10 px on the page follows it, and nothing would act anyway.
const swipeDuringStandstill = (row, acted) => withFreshWatch(SIM, async (watch) => {
  const name = `${row.name}: a swipe during a standstill of the UI`;
  const before = await openPower(watch);
  await watch.bentSwipe([SWIPE_START_X, row.y], [SWIPE_START_X + 6, row.y], RESTS_MS, [SWIPE_START_X + 40, row.y]);
  await sleep(MIDDLE_OF_REST_MS);
  await watch.standStill(STANDSTILL_MS);
  await sleep(HOLD_IS_OVER_MS);
  checks.check(`${name} does not act`, !looksLike(await watch.picture(name), acted), 'it acted, and nobody held the row');
  await sleep(HINT_IS_GONE_MS);
  checks.check(`${name} leaves the page as it was`, looksLike(await watch.picture(`${name} later`), before),
    'the screen changed');
});

// The long press of the desktop's Screen app: 0.9 s, only a little more than a hold needs.
const longPress = (row, acted, { standstill_ms }) => withFreshWatch(SIM, async (watch) => {
  const name = `${row.name}: a long press from the desktop${standstill_ms ? ' with a standstill of the UI' : ''}`;
  await openPower(watch);
  await watch.call('POST', '/api/input', { type: 'long', x: 200, y: row.y });
  if (standstill_ms) {
    await sleep(MIDDLE_OF_REST_MS);
    await watch.standStill(standstill_ms);
  }
  await sleep(HOLD_IS_OVER_MS + HINT_IS_GONE_MS);
  checks.check(`${name} acts`, looksLike(await watch.picture(name), acted), 'another screen than after a hold');
});

const actedScreens = [];
for (const row of ROWS) {
  const acted = await realHold(row);
  actedScreens.push(acted);
  for (const length of [...TOO_SHORT, ...LONG_ENOUGH]) await checkBackSwipe(row, length, acted, { slow: false });
  for (const length of [77, 200]) await checkBackSwipe(row, length, acted, { slow: true });
  await slopingDrag(row, acted);
  await swipeDuringStandstill(row, acted);
  for (const standstill_ms of [0, STANDSTILL_MS]) await longPress(row, acted, { standstill_ms });
}
checks.check('the two rows act differently', !looksLike(...actedScreens), 'the same last screen');
checks.exit();
