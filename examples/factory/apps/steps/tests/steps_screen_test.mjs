#!/usr/bin/env node
// The app, services/steps/ and its files together, on the simulator of the watch: a week from the file of a former start, steps
// that are walked while it is open, midnight, a restart, and the button that switches the counter on. Takes about a minute.
// With a folder it also leaves pictures of every state in two themes.
//
//   node apps/steps/tests/steps_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const STANDS_MS = 6000, OPENS_MS = 1500, FOLLOWS_MS = 2000, SAVES_MS = 32000;
const DO_NOT_SHOW_AGAIN = [250, 334];                  // under the hint of the first start
const COUNT_STEPS = [250, 150];
const DAY_S = 24 * 60 * 60, MINT = 0, MONO = 7, CLASSIC = 0;
const WEEK = [6120, 11873, 4302, 9950, 15240, 780, 8431];      // today is the last
const VERY_MANY = [1234567, 9999999, 88888, 9999999, 4000000, 7654321, 9999999];

const checks = new Checks();
const card = makeCard();
const file = (name) => join(card, 'sim_flash/config', name);
const read = (name) => JSON.parse(readFileSync(file(name), 'utf8'));
const today = Math.floor(Date.now() / 1000 / DAY_S), noon = today * DAY_S + DAY_S / 2;

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

const walk = (watch, count) => watch.call('POST', '/api/_dev/parts', { walk_steps: count });
const setClock = (watch, epoch) => watch.call('POST', '/api/time', { epoch, offset_min: 0 });

// As services/steps/ writes it: today, then the days before, the newest first.
function leaveSteps(counts, day = today) {
  const [now, ...before] = [...counts].reverse();
  const days = before.map((steps, i) => [day - 1 - i, steps]);
  writeFileSync(file('steps.json'), JSON.stringify({ today: day, steps: now, ...(days.length ? { before: days } : {}) }));
}

function change(settings) {
  writeFileSync(file('settings.json'), JSON.stringify({ ...read('settings.json'), ...settings }));
}

// The page opened on a watch that starts with what is in the files.
const onThePage = (work) => withWatchOn(card, { program, port, pictures, environment: { TZ: 'UTC' } }, async (watch) => {
  await sleep(STANDS_MS);
  await setClock(watch, noon);
  await watch.launch('Steps');
  await sleep(OPENS_MS);
  await work(watch);
  watch.mustRun();
});

async function pictureOf(name, counts, settings) {
  leaveSteps(counts);
  for (const [theme, preset] of [['mint', MINT], ['mono', MONO]]) {
    change({ theme: preset, ui_style: CLASSIC, ...settings });     // the other styles colour an app by its category
    await onThePage((watch) => watch.picture(`${name}-${theme}`));
  }
}

try {
  mkdirSync(dirname(file('steps.json')), { recursive: true });
  leaveSteps(WEEK);
  await withWatchOn(card, { program, port, environment: { TZ: 'UTC' } }, async (watch) => {
    await sleep(STANDS_MS);
    await watch.tap(...DO_NOT_SHOW_AGAIN);
    await sleep(OPENS_MS);
  });

  await onThePage(async (watch) => {
    const week = await watch.picture('week');
    await walk(watch, 1000);
    await sleep(FOLLOWS_MS);
    const later = await watch.picture('week-after-1000-steps');
    checks.check('steps that are walked are seen within two seconds', !looksLike(week, later), 'the page looks the same');
    await setClock(watch, noon + DAY_S);
    await sleep(FOLLOWS_MS);
    checks.check('...and so is a new day', !looksLike(later, await watch.picture('next-day')), 'the page looks the same');
    await walk(watch, 20);
    await sleep(SAVES_MS);
    const { today: day, steps, before } = read('steps.json');
    same('the file has the new day', [day, steps], [today + 1, 20]);
    same('...and the whole week before it', before, [...WEEK.slice(0, -1), 9431].map((count, i) => [today - 6 + i, count]).reverse());
    await setClock(watch, noon);
    await sleep(FOLLOWS_MS);
    checks.check('a clock set back shows the days as they were', looksLike(later, await watch.picture('clock-set-back')), 'the page looks different');
  });

  leaveSteps(WEEK);
  change({ count_steps: false });
  await onThePage(async (watch) => {
    const off = await watch.picture('off');
    await watch.tap(...COUNT_STEPS);
    await sleep(OPENS_MS);
    same('the button switches the counter on, and that is saved', read('settings.json').count_steps, true);
    checks.check('...and the days are there', !looksLike(off, await watch.picture('switched-on')), 'the page looks the same');
    const { steps } = await (await watch.call('GET', '/api/sensors')).json();
    same('...with the number of today', steps, WEEK.at(-1));
  });

  if (pictures) {
    await pictureOf('seven-days', WEEK, { count_steps: true });
    await pictureOf('only-today', [8431], { count_steps: true });
    await pictureOf('very-many', VERY_MANY, { count_steps: true });
    await pictureOf('counting-off', WEEK, { count_steps: false });
  }
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
