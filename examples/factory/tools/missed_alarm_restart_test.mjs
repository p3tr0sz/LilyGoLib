#!/usr/bin/env node
// Alarms over a restart, on the simulator of the watch: one whose minute passes while it is off rings after the start and
// not again after the next one, one missed by more leaves one notice, and settings.json of older firmware or with damaged
// minutes brings neither. Takes about three minutes, as the first alarm is really waited for.
//
//   node tools/missed_alarm_restart_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { Checks, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ALERT = 15;                                      // the effect of a ring (services/haptics/)
const USED = 1, ON = 2;                                // flags of a saved alarm
const LOOKED_MS = 8000;                                // from pairing until the shell stands and has read its clock
const MINUTE_MS = 60000;

// Around noon, wherever and whenever this runs, so that no alarm is on another day.
const hoursToNoon = 12 - new Date().getUTCHours();
process.env.TZ = `Etc/GMT${hoursToNoon > 0 ? '-' : '+'}${Math.abs(hoursToNoon)}`;

const checks = new Checks();
const card = makeCard();
const settingsFile = join(card, 'sim_flash/config/settings.json');
const on = (work) => withWatchOn(card, { program, port, pictures }, work);

// As the firmware counts: local time without a zone.
const minuteNow = () => Math.floor((Date.now() - new Date().getTimezoneOffset() * MINUTE_MS) / MINUTE_MS);
const once = (minute, more = {}) => ({ flags: USED | ON, hour: Math.floor(minute / 60) % 24, minute: minute % 60, days: 0, ...more });
const clock = ({ hour, minute }) => `${String(hour).padStart(2, '0')}:${String(minute).padStart(2, '0')}`;
const saved = () => JSON.parse(readFileSync(settingsFile, 'utf8')).alarms;
const isOn = (alarm) => (alarm.flags & ON) !== 0;
const hasRung = (watch) => watch.printed().includes(`[haptics] effect ${ALERT}\n`);
const notices = async (watch) => (await (await watch.call('GET', '/api/notify')).json()).items.map(({ title, body }) => `${title}: ${body}`);

function save(...alarms) {
  const free = { flags: 0, hour: 0, minute: 0, days: 0 };
  mkdirSync(dirname(settingsFile), { recursive: true });
  writeFileSync(settingsFile, JSON.stringify({ version: 1, alarms: [...alarms, free, free, free, free].slice(0, 4) }));
}

// Starts the watch and says what it did in its first seconds.
const start = (picture) => on(async (watch) => {
  await sleep(LOOKED_MS);
  watch.mustRun();
  if (picture) await watch.picture(picture);
  return { rang: hasRung(watch), notices: await notices(watch) };
});

function same(name, seen, expected) {
  checks.check(name, JSON.stringify(seen) === JSON.stringify(expected), `${JSON.stringify(seen)}, not ${JSON.stringify(expected)}`);
}

const NOTHING = { rang: false, notices: [] };

try {
  const at = minuteNow() + 2, alarm = once(at);
  save(alarm);                                         // as older firmware wrote it
  same('an alarm that is still to come does not ring', await start(), NOTHING);
  checks.check('...and the file has the minute after which it counts', saved()[0].counts_after >= at - 2 && saved()[0].counts_after < at,
    JSON.stringify(saved()[0]));
  while (minuteNow() <= at) await sleep(1000);
  same('an alarm whose minute passed while the watch was off rings after the start', await start('rings-late'), { rang: true, notices: [] });
  checks.check('...and is switched off, as it rings once', !isOn(saved()[0]) && saved()[0].counts_after === at, JSON.stringify(saved()[0]));
  same('...and not again after the next start', await start(), NOTHING);

  const missed = once(minuteNow() - 30, { counts_after: minuteNow() - 60 });
  save(missed);
  same('an alarm missed by half an hour leaves a notice', await start('missed'),
    { rang: false, notices: [`Missed alarm: ${clock(missed)} did not ring. It rings tomorrow at ${clock(missed)}.`] });
  checks.check('...and stays on', isOn(saved()[0]), JSON.stringify(saved()[0]));
  same('...but no second one after the next start', await start(), NOTHING);

  const past = [minuteNow() - 5, minuteNow() - 30];
  save(...past.map((minute) => once(minute)));
  same('alarms of older firmware neither ring nor are told for the past', await start(), NOTHING);
  save(once(past[0], { counts_after: -5 }), once(past[0], { counts_after: 1e300 }), once(past[1], { counts_after: 'x' }),
    once(past[1], { counts_after: minuteNow() + 100000 }));
  same('alarms with a damaged minute neither', await start(), NOTHING);
  checks.check('...and all stay on', saved().every(isOn), JSON.stringify(saved()));
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
