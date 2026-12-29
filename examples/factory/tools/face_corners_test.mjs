#!/usr/bin/env node
// The corners of the watch face for steps and calories, on the simulator of the watch: a tap on either opens Steps, a long
// press the list of what the corner can show. On a watch without that app a tap does nothing, and the long press
// works all the same. Takes about a minute.
//
//   node tools/face_corners_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { execFileSync } from 'node:child_process';
import { mkdirSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const TOOLS = dirname(fileURLToPath(import.meta.url));
const DEFAULT = 0, STEPS = 6, CALORIES = 7;            // of watch_slot_type_t in hal_interface.h; the battery changes by itself here
const CORNERS = { steps: [78, 90], calories: [418, 91] }, ALARM = [82, 338];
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

// The watch face with the two corners on top.
const onTheFace = (environment, work) => withWatchOn(card, { program, port, pictures, environment: { TZ: 'UTC', ...environment } }, async (watch) => {
  await sleep(STANDS_MS);
  await work(watch);
  watch.mustRun();
});

async function tap(watch, place) {
  await watch.tap(...place);
  await sleep(OPENS_MS);
}

async function back(watch) {
  await watch.swipe(...BACK);
  await sleep(OPENS_MS);
}

// Its clock at the beginning of a minute, so that nothing on it changes by itself.
async function pictureOfTheFace(watch, name) {
  await watch.call('POST', '/api/time', { epoch: NOON, offset_min: 0 });
  await sleep(OPENS_MS);
  return watch.picture(name);
}

async function longPressOpensTheList(watch, name, place) {
  const face = await pictureOfTheFace(watch, `${name}-face`);
  await watch.hold(...place);
  await sleep(OPENS_MS);
  checks.check(`a long press on ${name} opens what the corner can show`, !looksLike(face, await watch.picture(`${name}-list`)), 'the face is still there');
  same('...and no app', await watch.openApp(), '');
  await back(watch);
}

function withoutSteps() {
  const library = join(card, 'without_app.dylib');
  execFileSync('c++', ['-std=c++17', '-dynamiclib', '-undefined', 'dynamic_lookup', '-DSIM_WITHOUT_APP=steps_app',
    `-I${dirname(TOOLS)}`, '-o', library, join(TOOLS, 'sim_without_app.cpp')]);
  return { DYLD_INSERT_LIBRARIES: library };
}

try {
  mkdirSync(dirname(settings), { recursive: true });
  writeFileSync(settings, JSON.stringify({ version: 1, face_slots: [STEPS, CALORIES, DEFAULT, DEFAULT].map(slot) }));
  await onTheFace({}, async (watch) => {
    await tap(watch, DO_NOT_SHOW_AGAIN);
    for (const [name, place] of Object.entries(CORNERS)) {
      await tap(watch, place);
      same(`a tap on ${name} opens Steps`, await watch.openApp(), 'Steps');
      await back(watch);
      same('...and back closes it', await watch.openApp(), '');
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
