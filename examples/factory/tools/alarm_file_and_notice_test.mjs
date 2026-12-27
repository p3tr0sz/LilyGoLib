#!/usr/bin/env node
// What the alarms of the watch leave in settings.json over a start, on flash and card, also of an alarm with days in a later
// slot; that the notice of a missed alarm has its id and goes when the clock was wrong; that an alarm which rang too early
// comes on again; and what a flash that cannot be written brings. Takes about two minutes.
//
//   node tools/alarm_file_and_notice_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { chmodSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ALERT = 15;                                      // the effect of a ring (services/haptics/)
const USED = 1, ON = 2;                                // flags of a saved alarm
const LOOKED_MS = 8000;                                // from pairing until the shell stands and has read its clock
const MINUTE_MS = 60000, EVERY_DAY = 127;

// Around noon, wherever and whenever this runs, so that no alarm is on another day.
const hoursToNoon = 12 - new Date().getUTCHours();
process.env.TZ = `Etc/GMT${hoursToNoon > 0 ? '-' : '+'}${Math.abs(hoursToNoon)}`;
const offset = new Date().getTimezoneOffset();

const checks = new Checks();
const card = makeCard();
const flashFolder = join(card, 'sim_flash/config'), cardFolder = join(card, 'sim_sd/config');
const on = (work) => withWatchOn(card, { program, port, pictures }, async (watch) => {
  await sleep(LOOKED_MS);
  await work(watch);
});

// As the firmware counts: local time without a zone.
const minuteNow = () => Math.floor((Date.now() - offset * MINUTE_MS) / MINUTE_MS);
const FREE = { flags: 0, hour: 0, minute: 0, days: 0 };
const alarmAt = (minute, days, counts_after) => ({ flags: USED | ON, hour: Math.floor(minute / 60) % 24, minute: minute % 60, days, counts_after });
const isOn = (alarm) => (alarm.flags & ON) !== 0;
const text = JSON.stringify;

function saved(folder = flashFolder) {
  const file = join(folder, 'settings.json');
  return existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')).alarms : null;
}

function save(...alarms) {
  mkdirSync(flashFolder, { recursive: true });
  writeFileSync(join(flashFolder, 'settings.json'), text({ version: 1, alarms }));
}

const hasRung = (watch) => watch.printed().includes(`[haptics] effect ${ALERT}\n`);
const notices = async (watch) => (await (await watch.call('GET', '/api/notify')).json()).items;

// As a paired desktop does it, which counts as Network Time.
async function setClock(watch, minutes) {
  await watch.call('POST', '/api/time', { epoch: Math.floor(Date.now() / 1000) + minutes * 60, offset_min: -offset });
  await sleep(3000);
}

async function checkTheFileAfterALateRing() {
  const now = minuteNow(), at = now - 5;
  save(FREE, FREE, alarmAt(at, EVERY_DAY, now - 30), FREE);
  await on((watch) => checks.check('an alarm with days in the third slot rings late after the start', hasRung(watch), 'silent'));
  const file = saved();
  checks.check('...its slot has the minute it rang for, and it stays on', file[2].counts_after === at && isOn(file[2]), text(file));
  checks.check('...and no other slot has a minute', [0, 1, 3].every((slot) => file[slot].counts_after === undefined), text(file));
  checks.check('...the card has the same', text(saved(cardFolder)) === text(file), text(saved(cardFolder)));
  await on((watch) => checks.check('...and it does not ring again after the next start', !hasRung(watch), 'rang'));
}

async function checkTheNotice() {
  save(FREE, alarmAt(minuteNow() - 40, 0, minuteNow() - 90), FREE, FREE);
  await on(async (watch) => {
    let list = await notices(watch);
    checks.check('a missed alarm has one notice with the id of its slot', list.length === 1 && list[0].id === 'alarm-1', text(list));
    await setClock(watch, -20);
    list = await notices(watch);
    checks.check('...it stays when the clock goes back to a later minute', list.length === 1, text(list));
    await setClock(watch, -60);
    list = await notices(watch);
    checks.check('...and leaves the list when its minute is still to come', list.length === 0, text(list));
  });
}

async function checkARingThatWasTooEarly() {
  save(FREE, FREE, FREE, alarmAt(minuteNow() - 5, 0, minuteNow() - 90));
  await on((watch) => checks.check('an alarm that rings once rings late after the start', hasRung(watch), 'silent'));
  checks.check('...and is off', !isOn(saved()[3]), text(saved()));
  await on(async (watch) => {
    await setClock(watch, -60);
    checks.check('...but on again when the clock turns out to be ahead, after one more start', isOn(saved()[3]), text(saved()));
    checks.check('...and it does not ring before its minute', !hasRung(watch), 'rang');
  });
}

async function checkAFlashThatCannotBeWritten() {
  save(alarmAt(minuteNow() - 4, 0, minuteNow() - 90), FREE, FREE, FREE);
  rmSync(cardFolder, { recursive: true, force: true });
  chmodSync(flashFolder, 0o555);
  await on(async (watch) => {
    const list = await notices(watch);
    checks.check('an alarm from before the start that cannot be saved does not ring', !hasRung(watch), 'rang');
    checks.check('...but leaves its notice', list.length === 1 && list[0].id === 'alarm-0', text(list));
  });
  chmodSync(flashFolder, 0o755);
  checks.check('...and stays on in the file', isOn(saved()[0]), text(saved()));
}

try {
  await checkTheFileAfterALateRing();
  await checkTheNotice();
  await checkARingThatWasTooEarly();
  await checkAFlashThatCannotBeWritten();
} finally {
  if (existsSync(flashFolder)) chmodSync(flashFolder, 0o755);
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
