#!/usr/bin/env node
// The app, services/clock/, the ring page and settings.json together, on the simulator of the watch: which slot an alarm gets,
// also in a file of older firmware; that it rings, and is shown off or on as it then is; that every change of its days says
// when it rings; every way to end a snooze, and that it is silent after that and only then; a file that cannot be written;
// and the corners of the face that open the app. The test sets the clock, so nothing takes as long as it says.
//
//   node apps/alarm/tests/alarm_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator. macOS only.
import { mkdirSync, readFileSync, rmdirSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, looksLike, makeCard, sleep as sleepAtOnce, withWatchOn } from '../../../tools/fresh_watch.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ALERT = 15;                                      // the effect of a ring (services/haptics/)
const STANDS_MS = 6000, SETTLED_MS = 1500, TOAST_MS = 3000, MESSAGE_THERE_MS = 400, MINUTE_MS = 60000;
const RINGS_WITHIN_MS = 8000, SILENT_FOR_MS = 3000;
const START = 1766743740;                              // 10:09 on a Friday, where sim_still.c lets every start begin
const OFF = 1, ON = 3, FRIDAY = 32, EVERY_DAY = 127, WEEKDAYS = 62, WEEKENDS = 65;
const FREE = { flags: 0, hour: 0, minute: 0, days: 0 };

const FIRST = [200, 110], SECOND = [200, 218], CANCEL_SNOOZE = [428, 110];     // of the list
const SWITCH = [430, 110], TIME = [250, 200], REPEAT = [250, 290];             // of an alarm's page
const PRESET_EVERY_DAY = [250, 200], AT_THE_END = [250, 350];                  // the bin, "+" or the check mark of the wheels
const DAY_FRIDAY = [430, 167], DAY_SATURDAY = [430, 256];                      // of the days, scrolled to the end
const STOP = [250, 330], SNOOZE = [250, 230];
const BOTTOM_LEFT = [78, 330], TOP_LEFT = [78, 90];

// In small steps: should the computer sleep meanwhile, the simulator still gets nearly all of this time to work.
async function sleep(ms) {
  for (let left = ms; left > 0; left -= 250) await sleepAtOnce(Math.min(left, 250));
}

const checks = new Checks();
const faults = new SimulatorFaults();
const card = makeCard();
const settingsFile = join(card, 'sim_flash/config/settings.json');
const refusal = `${settingsFile}.tmp`;                 // a folder of this name, and the file cannot be written

const alarm = (hour, minute, days, flags = ON) => ({ flags, hour, minute, days });
const read = (file) => JSON.parse(readFileSync(file, 'utf8'));
const withoutMinute = ({ counts_after, ...others }) => others;
const saved = () => read(settingsFile).alarms.map(withoutMinute);
const write = (changed) => writeFileSync(settingsFile, JSON.stringify({ ...read(settingsFile), touch_guide_dismissed: true, ...changed }));
// As older firmware wrote them, without the minute they count from.
const save = (...alarms) => write({ alarms: [...alarms, FREE, FREE, FREE, FREE].slice(0, 4) });

const on = (work) => withWatchOn(card, { program, port, pictures, environment: { TZ: 'UTC' } }, async (watch) => {
  await sleep(STANDS_MS);
  await work(watch);
  watch.mustRun();
});

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

// What a tap saves: the simulator may be slow to write it, so this looks again.
async function becomes(name, seen, expected) {
  for (let i = 0; i < 40 && JSON.stringify(seen()) !== JSON.stringify(expected); i++) await sleep(250);
  same(name, seen(), expected);
}

async function tap(watch, place, settled_ms = SETTLED_MS) {
  await watch.tap(...place);
  await sleep(settled_ms);
}

async function open(watch) {
  await watch.wake();
  await watch.launch('Alarm');
  await sleep(SETTLED_MS);
}

async function back(watch) {
  await watch.swipe(40, 395, 470, 395);
  await sleep(SETTLED_MS);
}

async function close(watch) {
  await back(watch);
  for (let i = 0; i < 20 && await watch.openApp(); i++) await sleep(250);
  same('...the app is closed', await watch.openApp(), '');
}

async function toTheEnd(watch) {
  for (let i = 0; i < 2; i++) {
    await watch.swipe(490, 330, 490, 130);
    await sleep(SETTLED_MS);
  }
}

async function remove(watch) {
  await toTheEnd(watch);
  await watch.hold(...AT_THE_END);
  await sleep(SETTLED_MS);
}

const rings = (watch) => watch.printed().split(`[haptics] effect ${ALERT}\n`).length - 1;
// With the page of the ring there, when it rings.
async function ringsAfter(watch, step, wait_ms = RINGS_WITHIN_MS) {
  const before = rings(watch);
  await step();
  for (let waited = 0; waited < wait_ms && rings(watch) === before; waited += 250) await sleep(250);
  if (rings(watch) === before) return false;
  await sleep(SETTLED_MS);
  return true;
}
const ringsAt = (watch, minute, wait_ms) =>
  ringsAfter(watch, () => watch.call('POST', '/api/time', { epoch: START + (minute - 9) * 60, offset_min: 0 }), wait_ms);
const ringsAfterSnooze = (watch, wait_ms) => ringsAfter(watch, () => faults.moveClock(9 * MINUTE_MS), wait_ms);

async function shows(watch, name, expected) {
  checks.check(name, looksLike(await watch.picture(name), expected), 'something else');
}

// The list of these alarms, on a watch of its own.
async function listOf(name, ...alarms) {
  save(...alarms);
  let list;
  await on(async (watch) => {
    await open(watch);
    list = await watch.picture(name);
  });
  return list;
}

// Kept is every slot: which one an alarm has says also under which id its notice comes.
async function keepsTheSlots() {
  const [first, third, last] = [alarm(7, 30, WEEKDAYS), alarm(23, 59, EVERY_DAY), alarm(12, 5, 31, OFF)];
  save(first, FREE, third, last);
  let list;
  await on(async (watch) => {
    await open(watch);
    same('a file of older firmware stays as it is', saved(), [first, FREE, third, last]);
    await toTheEnd(watch);
    await tap(watch, AT_THE_END);
    await watch.picture('wheels');
    await tap(watch, AT_THE_END);
    await becomes('a new alarm gets the free slot, begins now and is on', saved, [first, alarm(10, 9, 0), third, last]);
    await becomes('...and the card has the same', () => read(join(card, 'sim_sd/config/settings.json')).alarms.map(withoutMinute), saved());
    await sleep(TOAST_MS);
    await close(watch);
    await open(watch);
    await tap(watch, FIRST);
    await remove(watch);
    await becomes('a deleted one leaves its slot to nobody', saved, [FREE, alarm(10, 9, 0), third, last]);
    await sleep(TOAST_MS);
    await close(watch);
    await open(watch);
    list = await watch.picture('three alarms');
  });
  await on(async (watch) => {
    await open(watch);
    await shows(watch, 'after a restart the list is the same', list);
  });
}

async function leavesOutWhatIsDamaged() {
  const list = await listOf('one alarm', FREE, alarm(6, 15, 42));
  save(alarm(24, 0, 0), alarm(6, 15, 42), alarm(7, 60, 0), FREE);
  await on(async (watch) => {
    await open(watch);
    await shows(watch, 'of a damaged file the alarms that are none are left out', list);
    checks.check('...and none of them rings', !await ringsAt(watch, 10, SILENT_FOR_MS), 'rang');
  });
}

async function isOffAfterItRang() {
  const list = await listOf('one that is off', alarm(10, 10, 0, OFF), alarm(10, 10, FRIDAY));
  save(alarm(10, 10, 0), alarm(10, 10, FRIDAY));
  await on(async (watch) => {
    await open(watch);
    checks.check('it rings over its list', await ringsAt(watch, 10), 'silent');
    await tap(watch, STOP);
    await shows(watch, '...and one that rings once is off in the list then, one with days on', list);
    await becomes('...as in the file', () => saved().slice(0, 2), [alarm(10, 10, 0, OFF), alarm(10, 10, FRIDAY)]);
  });
  save(alarm(10, 10, 0));
  await on(async (watch) => {
    await open(watch);
    await tap(watch, FIRST);
    const page = await watch.picture('page, on');
    checks.check('it rings over its page', await ringsAt(watch, 10), 'silent');
    await tap(watch, STOP);
    checks.check('...whose switch is off then', !looksLike(await watch.picture('page, off'), page), 'still on');
    await tap(watch, SWITCH);
    await becomes('...and switches it on again', () => saved()[0], alarm(10, 10, 0));
  });
}

async function ringsWhenItWasChangedHere() {
  save(alarm(10, 10, FRIDAY, OFF), alarm(10, 11, 0, OFF), alarm(10, 12, 0));
  await on(async (watch) => {
    await open(watch);
    await tap(watch, FIRST);
    await tap(watch, SWITCH);
    await back(watch);
    await tap(watch, SECOND);
    await tap(watch, TIME);
    await tap(watch, AT_THE_END);
    await becomes('a time that is confirmed switches the alarm on', () => saved()[1], alarm(10, 11, 0));
    await back(watch);
    await close(watch);
    checks.check('one that was switched on rings while the app is closed', await ringsAt(watch, 10), 'silent');
    await tap(watch, STOP);
    checks.check('...so does one whose time was confirmed', await ringsAt(watch, 11), 'silent');
    await tap(watch, STOP);
    checks.check('...and one that nobody touched', await ringsAt(watch, 12), 'silent');
    await tap(watch, STOP);
    await open(watch);
    await watch.picture('opened after three rings');
    await becomes('...and only the one with days is still on', () => saved().slice(0, 3),
      [alarm(10, 10, FRIDAY), alarm(10, 11, 0, OFF), alarm(10, 12, 0, OFF)]);
  });
}

async function isSilentWhenItIsOffOrGone() {
  save(alarm(10, 10, FRIDAY), alarm(10, 11, FRIDAY));
  await on(async (watch) => {
    await open(watch);
    await tap(watch, FIRST);
    await tap(watch, SWITCH);
    await back(watch);
    await tap(watch, SECOND);
    await remove(watch);
    await becomes('one is off and the other deleted', () => saved().slice(0, 2), [alarm(10, 10, FRIDAY, OFF), FREE]);
    checks.check('one that was switched off is silent', !await ringsAt(watch, 10, SILENT_FOR_MS), 'rang');
    checks.check('...so is a deleted one', !await ringsAt(watch, 11, SILENT_FOR_MS), 'rang');
  });
}

// The part of a picture where a message is, below the two switches that this touches.
const bottomOf = (picture) => picture.subarray(Math.floor(picture.length * 3 / 8) * 2);

// Each change comes while the message before it is still there. It is 10:09 on a Friday, and the alarm is one of 7:30:
// Friday is in a week, Saturday and "Once" are tomorrow.
async function saysAfterEachChangeOfTheDaysWhenItRings() {
  save(alarm(7, 30, 0));
  await on(async (watch) => {
    await open(watch);
    await tap(watch, FIRST);
    await tap(watch, REPEAT);
    await toTheEnd(watch);
    const saidAfter = async (name, place) => {
      await tap(watch, place, MESSAGE_THERE_MS);
      return bottomOf(await watch.picture(name));
    };
    const nothing = bottomOf(await watch.picture('days'));
    const inAWeek = await saidAfter('Friday picked', DAY_FRIDAY);
    const tomorrow = await saidAfter('Saturday picked too', DAY_SATURDAY);
    const inAWeekAgain = await saidAfter('Saturday taken away', DAY_SATURDAY);
    const once = await saidAfter('Friday taken away, so once', DAY_FRIDAY);
    await sleep(TOAST_MS);
    const later = bottomOf(await watch.picture('days, later'));
    const says = (message) => !looksLike(message, nothing);
    checks.check('a first day says when it rings', says(inAWeek), 'nothing');
    checks.check('...an earlier one says another time', says(tomorrow) && !looksLike(tomorrow, inAWeek), 'nothing or the old time');
    checks.check('...taken away, the first time is said again', says(inAWeekAgain) && looksLike(inAWeekAgain, inAWeek), 'nothing or something else');
    checks.check('...without the last day it says tomorrow', says(once) && looksLike(once, tomorrow), 'nothing or something else');
    checks.check('...and the last message goes by itself', looksLike(later, nothing), 'still there');
    await becomes('...and the alarm is on and rings once', () => saved()[0], alarm(7, 30, 0));
  });
}

// Rings and is snoozed over the open list; `change` ends with the list in front.
async function snoozed(days, change) {
  save(alarm(10, 10, days));
  await on(async (watch) => {
    await open(watch);
    checks.check('it rings', await ringsAt(watch, 10), 'silent');
    await tap(watch, SNOOZE);
    await sleep(TOAST_MS);
    await change(watch);
  });
}

async function snoozeGoesOn() {
  const without = await listOf('off', alarm(10, 10, 0, OFF));
  await snoozed(0, async (watch) => {
    const list = await watch.picture('snoozed');
    checks.check('...and its snooze is above the list', !looksLike(list, without), 'nothing');
    await tap(watch, FIRST);
    await shows(watch, 'a tap beside the button leaves the snooze', list);
    checks.check('...so it rings again', await ringsAfterSnooze(watch), 'silent');
    await tap(watch, STOP);
    await shows(watch, '...and stopped then, it is gone from the list', without);
  });
  await snoozed(0, async (watch) => {
    await tap(watch, SECOND);
    await tap(watch, SWITCH);
    await becomes('switched on again the alarm is on', () => saved()[0], alarm(10, 10, 0));
    checks.check('...and its snooze rings all the same', await ringsAfterSnooze(watch), 'silent');
  });
  await snoozed(0, async (watch) => {
    await close(watch);
    checks.check('a snooze rings while the app is closed', await ringsAfterSnooze(watch), 'silent');
  });
}

async function snoozeEnds() {
  const ways = {
    'its button': (watch) => tap(watch, CANCEL_SNOOZE),
    'the bin': async (watch) => { await tap(watch, SECOND); await remove(watch); },
    'the switch': async (watch) => { await tap(watch, SECOND); await tap(watch, SWITCH); },
    'other days': async (watch) => { await tap(watch, SECOND); await tap(watch, REPEAT); await tap(watch, PRESET_EVERY_DAY); },
    'another time': async (watch) => {
      await tap(watch, SECOND);
      await tap(watch, TIME);
      await watch.swipe(180, 150, 180, 110);
      await sleep(SETTLED_MS);
      await tap(watch, AT_THE_END);
    },
  };
  for (const [name, end] of Object.entries(ways)) {
    await snoozed(FRIDAY, async (watch) => {
      const before = JSON.stringify(saved());
      await end(watch);
      if (name !== 'its button') await becomes(`${name} is saved`, () => JSON.stringify(saved()) !== before, true);
      await watch.picture(`after ${name}`);
      checks.check(`${name} ends the snooze for good`, !await ringsAfterSnooze(watch, SILENT_FOR_MS), 'rang');
    });
  }
}

async function holdsWithoutAFile() {
  const before = [alarm(10, 10, FRIDAY, OFF), alarm(10, 11, WEEKENDS), FREE, FREE];
  save(...before);
  mkdirSync(refusal);
  try {
    await on(async (watch) => {
      await open(watch);
      await tap(watch, FIRST);
      await tap(watch, SWITCH, 700);
      await watch.picture('not saved');
      same('what cannot be saved is not in the file', saved(), before);
      checks.check('...and the alarm rings', await ringsAt(watch, 10), 'silent');
      await tap(watch, STOP);
      rmdirSync(refusal);
      await tap(watch, TIME);
      await tap(watch, AT_THE_END);
      await becomes('confirmed once more it is saved', () => saved()[0], alarm(10, 10, FRIDAY));
    });
  } finally {
    rmSync(refusal, { recursive: true, force: true });
  }
}

// FNV-1a, as app_text_hash() in core/app/app_past_names.cpp.
const hashOf = (text) => [...text].reduce((hash, letter) => Math.imul(hash ^ letter.charCodeAt(0), 16777619) >>> 0, 2166136261);

async function opensFromTheFace() {
  const BUILT_IN = { type: 0, app: 0 }, NONE = { type: 1, app: 0 }, clockTools = { type: 2, app: hashOf('Clock Tools') };
  save(alarm(7, 30, WEEKDAYS));
  for (const [name, corners, place] of [
    ['the corner that has always been there', [BUILT_IN, BUILT_IN, BUILT_IN, BUILT_IN], BOTTOM_LEFT],
    ['a corner saved as "Clock Tools"', [clockTools, NONE, NONE, NONE], TOP_LEFT],
  ]) {
    write({ face_slots: corners });
    await on(async (watch) => {
      await watch.wake();
      await sleep(SETTLED_MS);
      await watch.picture(name);
      await tap(watch, place);
      same(`${name} opens Alarm`, await watch.openApp(), 'Alarm');
      await tap(watch, FIRST);
      await tap(watch, SWITCH);
      await becomes('...which works', () => saved()[0], alarm(7, 30, WEEKDAYS, name.includes('Tools') ? ON : OFF));
    });
  }
}

try {
  await keepsTheSlots();
  await leavesOutWhatIsDamaged();
  await isOffAfterItRang();
  await ringsWhenItWasChangedHere();
  await isSilentWhenItIsOffOrGone();
  await saysAfterEachChangeOfTheDaysWhenItRings();
  await snoozeGoesOn();
  await snoozeEnds();
  await holdsWithoutAFile();
  await opensFromTheFace();
} finally {
  faults.end();
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
