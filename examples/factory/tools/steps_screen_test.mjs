#!/usr/bin/env node
// The step counter on the simulator of the watch: it counts with no corner for it, starts again at midnight, goes on after
// a restart, and its switch in Settings empties the corners until one of them is chosen for steps. Takes about a minute.
//
//   node tools/steps_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { Checks, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const OTHER = 3, STEPS = 6, CALORIES = 7;              // of watch_slot_type_t in hal_interface.h; 3 is the battery
const TOP_LEFT = [78, 90], TOP_RIGHT = [418, 91];
const DO_NOT_SHOW_AGAIN = [250, 334];                  // under the hint of the first start
const STEPS_IN_LIST = [82, 260];                       // of what a corner can show, when it shows calories
const LIST_DOWN = [250, 380, 250, 130], STEPS_IN_SETTINGS = [150, 162], SWITCH = [430, 144], BACK = [40, 270, 470, 270];
const STANDS_MS = 6000, OPENS_MS = 1500;
const DAY_S = 24 * 60 * 60;

const checks = new Checks();
const card = makeCard();
const config = (name) => join(card, 'sim_flash/config', name);
const on = (work) => withWatchOn(card, { program, port, pictures, environment: { TZ: 'UTC' } }, async (watch) => {
  await sleep(STANDS_MS);
  await work(watch);
  watch.mustRun();
});

const steps = async (watch) => (await (await watch.call('GET', '/api/sensors')).json()).steps;
const walk = (watch, count) => watch.call('POST', '/api/_dev/parts', { walk_steps: count });
const setClock = (watch, epoch) => watch.call('POST', '/api/time', { epoch, offset_min: 0 });
const settings = () => JSON.parse(readFileSync(config('settings.json'), 'utf8'));
const tap = async (watch, [x, y]) => { await watch.tap(x, y); await sleep(OPENS_MS); };

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

const corners = (topLeft, topRight) => ({ face_slots: [topLeft, topRight, OTHER, OTHER].map((type) => ({ type, app: 0 })) });

// What the corner shows, without the rest of the face, whose clock goes on.
async function corner(watch, name, [x, y]) {
  const width = 502, half = 30, pixels = await watch.picture(name);
  const top = y - 79 - half, rows = [];                // picture() leaves the title bar out
  for (let row = Math.max(top, 0); row < top + 2 * half; row++) {
    rows.push(pixels.subarray((row * width + x - half) * 2, (row * width + x + half) * 2));
  }
  return Buffer.concat(rows).toString('base64');
}

async function switchInSettings(watch, picture) {
  await watch.launch('Settings');
  await sleep(OPENS_MS);
  await watch.swipe(...LIST_DOWN);
  await sleep(OPENS_MS);
  await tap(watch, STEPS_IN_SETTINGS);
  await tap(watch, SWITCH);
  await watch.picture(picture);
  for (let pages = 2; pages > 0; pages--) {
    await watch.swipe(...BACK);
    await sleep(OPENS_MS);
  }
}

try {
  const noon = Math.floor(Date.now() / 1000 / DAY_S) * DAY_S + DAY_S / 2;
  mkdirSync(dirname(config('settings.json')), { recursive: true });
  writeFileSync(config('settings.json'), JSON.stringify({ version: 1, ...corners(OTHER, OTHER) }));    // of older firmware
  writeFileSync(config('steps.json'), '{"year":126,"day":0,"steps":81234}\n');
  await on(async (watch) => {
    await tap(watch, DO_NOT_SHOW_AGAIN);
    await setClock(watch, noon);
    same('after an update the count starts at 0, whatever the old file says', await steps(watch), 0);
    await walk(watch, 4000);
    same('it counts with no corner for it', await steps(watch), 4000);
    await setClock(watch, noon + DAY_S / 2 - 15);       // on a busy Mac the answer takes more than a second
    same('it stays until shortly before midnight', await steps(watch), 4000);
    await setClock(watch, noon + DAY_S);
    same('it starts again on the next day', await steps(watch), 0);
    await walk(watch, 30);
    await setClock(watch, noon);
    same('a clock set back finds the count of that day', await steps(watch), 4000);
    await sleep(32000);                                // it is written every half a minute
  });

  writeFileSync(config('settings.json'), JSON.stringify({ ...settings(), ...corners(STEPS, CALORIES) }));
  await on(async (watch) => {
    await setClock(watch, noon);
    same('a restart keeps today', await steps(watch), 4000);
    await setClock(watch, noon + DAY_S);
    same('...and the other day', await steps(watch), 30);
    await setClock(watch, noon);
    await sleep(OPENS_MS);
    const numbers = [await corner(watch, 'numbers', TOP_LEFT), await corner(watch, 'numbers', TOP_RIGHT)];

    await switchInSettings(watch, 'switched-off');
    same('the switch in Settings stops the counting', await steps(watch), null);
    same('...and is saved', settings().count_steps, false);
    await walk(watch, 500);
    const dashes = [await corner(watch, 'dashes', TOP_LEFT), await corner(watch, 'dashes', TOP_RIGHT)];
    checks.check('...and both corners change', dashes.every((picture, i) => picture !== numbers[i]), 'one looks the same');

    await switchInSettings(watch, 'switched-on');
    same('switched on again it has the number of today, without what was walked meanwhile', await steps(watch), 4000);
    same('...and that is saved', settings().count_steps, true);
    const again = [await corner(watch, 'numbers-again', TOP_LEFT), await corner(watch, 'numbers-again', TOP_RIGHT)];
    checks.check('...and both corners show it', again.every((picture, i) => picture === numbers[i]), 'one looks different');
    await switchInSettings(watch, 'switched-off-again');
  });

  await on(async (watch) => {
    same('off holds after a restart', await steps(watch), null);
    await watch.hold(...TOP_RIGHT);
    await sleep(OPENS_MS);
    await watch.picture('what-a-corner-can-show');
    await tap(watch, STEPS_IN_LIST);
    same('a corner that is chosen for steps shows them', settings().face_slots[1].type, STEPS);
    same('...and switches the counter on', settings().count_steps, true);
    await walk(watch, 7);
    checks.check('...so it counts', (await steps(watch)) >= 7, String(await steps(watch)));
  });
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
