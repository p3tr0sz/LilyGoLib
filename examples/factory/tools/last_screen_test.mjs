#!/usr/bin/env node
// "Powering off..." and "Restarting..." are the last screen on a watch, but the simulator goes on behind it, and so does a
// watch until its power is gone. A deep sleep that fails, as it always does here, leads back to Power. What the shell does every second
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
// The battery is in an upper slot of the face, and the time in the middle.
const lowerSlots = (picture) => picture.subarray(Math.floor(picture.length * 0.7));
const holdAt = (x, y) => (watch) => watch.hold(x, y);

const WAYS = [
  { name: 'Power, Power off', open: openPower, act: holdAt(200, 110) },
  { name: 'Power, Restart', open: openPower, act: holdAt(200, 310) },
  { name: 'Power menu on the face, Power off', open: openMenu, act: holdAt(250, 117) },
  { name: 'Power menu on the face, Restart', open: openMenu, act: holdAt(250, 293) },
];

const checks = new Checks();
const lastScreens = {};                                 // of each action, one picture for each way to it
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
    (lastScreens[name.split(', ')[1]] ??= []).push(after);
  });
}
for (const [action, [fromApp, fromMenu]] of Object.entries(lastScreens)) {
  checks.check(`${action}: the same last screen from Power and from the power menu`, fromMenu && looksLike(fromApp, fromMenu),
    'two different ones');
}
checks.check('Power off and Restart end differently', !looksLike(lastScreens['Power off'][0], lastScreens.Restart[0]), 'the same screen');

// A message that is open stays below the last screen, as whatever else lies over everything.
await withFreshWatch(SIM, async (watch) => {
  await watch.call('POST', '/api/notify', { title: 'Hello', vibrate: false });
  await sleep(OPENS_MS);
  checks.check('a message is open', (await watch.resources()).message_open, 'none');
  await openMenu(watch);
  await sleep(OPENS_MS);
  await holdAt(250, 117)(watch);
  await sleep(EVERY_TIMER_HAS_RUN_MS);
  checks.check('Power off over a message: the same last screen', looksLike(await watch.picture('last screen over a message'), lastScreens['Power off'][0]),
    'another one');
});

// The power chip refuses, as that of the pager does when USB comes at the last moment.
await withFreshWatch(SIM, async (watch) => {
  await openPower(watch);
  await sleep(OPENS_MS);
  await watch.call('POST', '/api/_dev/battery', { mv: 4000, refuse_shutdown: true });
  await holdAt(200, 110)(watch);
  await sleep(EVERY_TIMER_HAS_RUN_MS);
  await watch.picture('refused');
  checks.check('refused: a message says so', (await watch.resources()).message_open, 'none is open');
  checks.check('refused: the display is lit', (await (await watch.call('GET', '/api/_dev/display')).json()).backlight > 0, 'it is dark');
  await watch.tap(250, 340);
  await sleep(OPENS_MS);
  await watch.swipe(40, 270, 470, 270);
  await sleep(OPENS_MS);
  checks.check('refused: Power can be left', (await watch.openApp()) === '', 'it is still open');
});

await withFreshWatch(SIM, async (watch) => {
  const face = lowerSlots(await watch.picture('face before the menu'));
  await watch.call('POST', '/api/_dev/battery', { mv: 4000, refuse_shutdown: true });
  await openMenu(watch);
  await sleep(OPENS_MS);
  await holdAt(250, 117)(watch);
  await sleep(EVERY_TIMER_HAS_RUN_MS);
  checks.check('refused from the power menu: a message says so', (await watch.resources()).message_open, 'none is open');
  await watch.tap(250, 340);
  await sleep(OPENS_MS);
  checks.check('refused from the power menu: then the face is there', looksLike(lowerSlots(await watch.picture('after the menu')), face), 'another screen');
});

await withFreshWatch(SIM, async (watch) => {
  await openPower(watch);
  await sleep(OPENS_MS);
  const before = await watch.picture('Power before the sleep');
  for (const time of [1, 2]) {
    await holdAt(200, 210)(watch);
    await sleep(EVERY_TIMER_HAS_RUN_MS);
    checks.check(`sleep ${time} failed: Power is there again`, looksLike(await watch.picture(`after sleep ${time}`), before),
      'another screen');
  }
  await watch.swipe(40, 270, 470, 270);
  await sleep(OPENS_MS);
  checks.check('after a failed sleep Power can be left', (await watch.openApp()) === '', 'it is still open');
});
checks.exit();
