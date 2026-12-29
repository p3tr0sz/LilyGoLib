#!/usr/bin/env node
// The corners of the watch face that show a value, on the simulator of the watch: a tap opens the app that belongs to the
// value, a long press the list of what the corner can show. On a watch without that app a tap does nothing, and the long
// press works all the same. Takes about a minute and a half.
//
//   node tools/face_corners_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const TOOLS = dirname(fileURLToPath(import.meta.url));
const DEFAULT = 0, BATTERY = 3, DATE = 5, STEPS = 6, CALORIES = 7;     // of watch_slot_type_t in hal_interface.h
const TOP_LEFT = [78, 90], TOP_RIGHT = [418, 91], ALARM = [82, 338], EMPTY = [250, 80];
const CORNERS = { steps: TOP_LEFT, calories: TOP_RIGHT };
const DO_NOT_SHOW_AGAIN = [250, 334];                  // under the hint of the first start
const BACK = [40, 270, 470, 270];
const NOON = Date.UTC(2026, 11, 29, 12) / 1000;
const STANDS_MS = 6000, OPENS_MS = 1500;

const checks = new Checks();
const card = makeCard();
const settings = join(card, 'sim_flash/config/settings.json');
const slot = (type) => ({ type, app: 0 });

function same(name, seen, expected) {
  checks.check(name, seen === expected, `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

// What the two corners on top show. The battery changes by itself here, so no picture is compared while it is there.
function showOnTop(left, right) {
  const kept = existsSync(settings) ? JSON.parse(readFileSync(settings, 'utf8')) : { version: 1 };
  writeFileSync(settings, JSON.stringify({ ...kept, face_slots: [left, right, DEFAULT, DEFAULT].map(slot) }));
}

const onTheFace = (environment, work) => withWatchOn(card, { program, port, pictures, environment: { TZ: 'UTC', ...environment } }, async (watch) => {
  await sleep(STANDS_MS);
  await work(watch);
  watch.mustRun();
});

async function tap(watch, place) {
  await watch.tap(...place);
  await sleep(OPENS_MS);
}

// A swipe during a standstill of the UI does nothing, as on a busy computer, so one that changed nothing is made again.
async function back(watch) {
  const before = await watch.picture('before-back');
  for (let tries = 0; tries < 2; tries++) {
    await watch.swipe(...BACK);
    await sleep(OPENS_MS);
    if (!looksLike(before, await watch.picture('after-back'))) return;
  }
}

// Its clock at the beginning of a minute, so that nothing on it changes by itself.
async function pictureOfTheFace(watch, name) {
  await watch.call('POST', '/api/time', { epoch: NOON, offset_min: 0 });
  await sleep(OPENS_MS);
  return watch.picture(name);
}

async function pictureAfterHolding(watch, name, place) {
  await watch.hold(...place);
  await sleep(OPENS_MS);
  return watch.picture(name);
}

// A finger on the empty face opens a page too: the one with all four corners.
async function longPressOpensTheList(watch, name, place) {
  const face = await pictureOfTheFace(watch, `${name}-face`);
  const all_corners = await pictureAfterHolding(watch, `${name}-beside`, EMPTY);
  checks.check('a long press on the empty face opens the page with all corners', !looksLike(face, all_corners), 'the face is still there');
  await back(watch);
  const list = await pictureAfterHolding(watch, `${name}-list`, place);
  checks.check(`...and one on ${name} what this corner can show`, !looksLike(face, list) && !looksLike(all_corners, list), 'it is the face or the page with all corners');
  same('...and no app', await watch.openApp(), '');
  await back(watch);
}

async function tapOpens(watch, name, place, app) {
  await tap(watch, place);
  same(`a tap on ${name} opens ${app}`, await watch.openApp(), app);
  await back(watch);
  same('...and back closes it', await watch.openApp(), '');
}

function withoutSteps() {
  const library = join(card, 'without_app.dylib');
  execFileSync('c++', ['-std=c++17', '-dynamiclib', '-undefined', 'dynamic_lookup', '-DSIM_WITHOUT_APP=steps_app',
    `-I${dirname(TOOLS)}`, '-o', library, join(TOOLS, 'sim_without_app.cpp')]);
  return { DYLD_INSERT_LIBRARIES: library };
}

try {
  mkdirSync(dirname(settings), { recursive: true });
  showOnTop(BATTERY, DATE);
  await onTheFace({}, async (watch) => {
    await tap(watch, DO_NOT_SHOW_AGAIN);
    await tapOpens(watch, 'the battery', TOP_LEFT, 'Power');
    await tapOpens(watch, 'the date', TOP_RIGHT, 'Alarm');
  });

  showOnTop(STEPS, CALORIES);
  await onTheFace({}, async (watch) => {
    for (const [name, place] of Object.entries(CORNERS)) {
      await tapOpens(watch, name, place, 'Steps');
      await longPressOpensTheList(watch, name, place);
    }
  });

  await onTheFace(withoutSteps(), async (watch) => {
    const refused = await watch.launch('Steps').then(() => 0, ({ status }) => status);
    checks.check('this watch has no Steps', refused >= 400 && refused < 500, `launching it: ${refused}`);
    for (const [name, place] of Object.entries(CORNERS)) {
      const face = await pictureOfTheFace(watch, `${name}-without-app`);
      await tap(watch, place);
      same(`without the app a tap on ${name} opens nothing`, await watch.openApp(), '');
      checks.check('...and the face stays', looksLike(face, await watch.picture(`${name}-without-app-tapped`)), 'it looks different');
      await longPressOpensTheList(watch, name, place);
    }
    await tap(watch, ALARM);
    same('...while the corner of another app still opens it', await watch.openApp(), 'Alarm');
  });
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
