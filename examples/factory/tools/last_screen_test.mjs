#!/usr/bin/env node
// "Powering off...", "Restarting..." and "Entering deep sleep..." are the last screen on a watch, but the simulator goes on
// behind it, and so does a watch until its power is gone or when it could not sleep. What the shell does every second
// must then still find its objects. Freed memory is unmapped here (macOS's libgmalloc), so one look at a deleted object
// ends the simulator; without that it mostly reads zeros and nobody notices.
//
//   node tools/last_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator. macOS only.
import { Checks, looksLike, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SIM = { program, port, pictures, environment: { DYLD_INSERT_LIBRARIES: '/usr/lib/libgmalloc.dylib' } };
const OPENS_MS = 1500;
const EVERY_TIMER_HAS_RUN_MS = 3000;                    // the slowest of the shell runs every second

const openPower = (watch) => watch.launch('Power');
const openMenu = (watch) => watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
const holdAt = (x, y) => (watch) => watch.hold(x, y);
const tapAt = (x, y) => (watch) => watch.tap(x, y);

const WAYS = [
  { name: 'Power, Power off', open: openPower, act: holdAt(200, 110) },
  { name: 'Power, Sleep', open: openPower, act: tapAt(200, 210) },
  { name: 'Power, Restart', open: openPower, act: holdAt(200, 310) },
  { name: 'Power menu on the face, Power off', open: openMenu, act: holdAt(250, 121) },
  { name: 'Power menu on the face, Restart', open: openMenu, act: holdAt(250, 209) },
];

const checks = new Checks();
for (const { name, open, act } of WAYS) {
  await withFreshWatch(SIM, async (watch) => {
    await open(watch);
    await sleep(OPENS_MS);
    const before = await watch.picture(`${name} before`);
    await act(watch);
    await sleep(EVERY_TIMER_HAS_RUN_MS);
    const after = await watch.picture(`${name} after`).catch((error) => error);
    checks.check(`${name}: the simulator goes on`, !(after instanceof Error), after.message);
    if (after instanceof Error) return;
    checks.check(`${name}: shows the last screen`, !looksLike(after, before), 'the screen is as before');
  });
}
checks.exit();
