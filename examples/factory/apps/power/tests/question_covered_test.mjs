#!/usr/bin/env node
// On the simulator of the watch: something comes over the question before the watch ends ("A recording is still running"), and a
// person taps twice on its button, below which "Power off anyway" lies. Nothing may end, however late the second tap is.
//
//   node apps/power/tests/question_covered_test.mjs <simulator binary> <port> [<folder for pictures> [<scene>...]]
// Not in run_checks.sh: needs a simulator. The two scenes with alarms take about 6 minutes each: one rings every minute.
import { Checks, looksLike, sleep } from '../../../tools/fresh_watch.mjs';
import { onFreshWatch, onWatchThatHas } from '../../../tools/dark_watch.mjs';
import { slowUpload } from '../../../tools/slow_upload.mjs';

const [program, port, pictures = null, ...only] = process.argv.slice(2);
const SIM = { program, port, pictures };
const checks = new Checks();
const OPENS_MS = 1500, GONE_AFTER_MS = 2500;
const POWER_OFF = [200, 110], STOP = [250, 340], SNOOZE = [250, 240], NOT_NOW = [250, 357];
const BETWEEN_TAPS_MS = [100, 300, 600, 1000];
const ASKS_BEFORE_IT_RINGS_MS = 12 * 1000, MINUTE_MS = 60 * 1000;
const NEVER_DARK = { screen_timeout_s: 0 }, WITHIN_MS = 12 * 1000;

const read = async (watch, path) => (await watch.call('GET', path)).json();
const mayGoDark = async (watch) => (await read(watch, '/api/_dev/display')).may_go_dark;
const until = async (time) => { while (Date.now() < time) await sleep(100); };

async function openPowerWhileRecording(watch) {
  await watch.call('POST', '/api/recorder/start', { path: '/sd/long.wav', max_s: 600 });
  await watch.launch('Power');
  await sleep(OPENS_MS);
}

// The picture of the question, which has to be there.
async function ask(watch, name) {
  const page = await watch.picture(`${name}, page`);
  await watch.hold(...POWER_OFF);
  await sleep(OPENS_MS);
  const question = await watch.picture(`${name}, question`);
  checks.check(`${name}: it asks`, !looksLike(question, page) && !await mayGoDark(watch), 'the page is as before, or nothing keeps the light on');
  return { page, question };
}

async function expectCancelled(watch, name, { page, question }) {
  const now = await watch.picture(`${name}, after it`);
  checks.check(`${name}: the question is gone`, looksLike(now, page) && !looksLike(now, question), 'another screen than the page');
  const { shutdowns, sleeps, restarts } = await read(watch, '/api/_dev/battery');
  checks.check(`${name}: nothing ends`, shutdowns + sleeps + restarts === 0, `off ${shutdowns}, sleep ${sleeps}, restart ${restarts}`);
  checks.check(`${name}: nothing keeps the light on`, await mayGoDark(watch), 'something does');
}

async function tapTwice(watch, place, between_ms) {
  await watch.tap(...place);
  await sleep(between_ms);
  await watch.tap(...place);
  await sleep(GONE_AFTER_MS);
}

async function tappedTwiceOnTheAlarm(word, place) {
  const first = Math.ceil((Date.now() + 30 * 1000) / MINUTE_MS) * MINUTE_MS;
  const times = BETWEEN_TAPS_MS.map((_, i) => first + i * MINUTE_MS);
  const alarms = times.map((time) => ({ flags: 3, hour: new Date(time).getHours(), minute: new Date(time).getMinutes(), days: 0 }));
  await onWatchThatHas(SIM, checks)({ alarms, ...NEVER_DARK }, async (dark, watch) => {
    await openPowerWhileRecording(watch);
    for (const [i, between_ms] of BETWEEN_TAPS_MS.entries()) {
      const name = `${word} twice within ${between_ms} ms`;
      await until(times[i] - ASKS_BEFORE_IT_RINGS_MS);
      const pages = await ask(watch, name);
      await until(times[i] + 3000);
      const rings = await watch.picture(`${name}, rings`);
      checks.check(`${name}: the alarm rings`, !looksLike(rings, pages.question) && !looksLike(rings, pages.page), 'it does not');
      await tapTwice(watch, place, between_ms);
      await expectCancelled(watch, name, pages);
    }
    watch.mustRun();
  });
}

// It believes only several readings in a row.
async function isLowBatteryShown(watch) {
  for (const end = Date.now() + WITHIN_MS; Date.now() < end; await sleep(100)) {
    if ((await read(watch, '/api/_dev/battery')).shown) return true;
  }
  return false;
}

// A recording would keep the watch from switching off for the battery, which counts nothing down then.
async function tappedTwiceOnTheLowBattery() {
  await onFreshWatch(SIM, checks)(async (dark, watch) => {
    await dark.settings(NEVER_DARK);
    await openPowerWhileRecording(watch);
    for (const between_ms of BETWEEN_TAPS_MS) {
      const name = `"Not now" twice within ${between_ms} ms`;
      const pages = await ask(watch, name);
      await watch.call('POST', '/api/_dev/battery', { mv: 3200, read_every_ms: 200, countdown_ms: 60000, put_off_ms: 60000 });
      checks.check(`${name}: the page comes`, await isLowBatteryShown(watch), 'it does not');
      await tapTwice(watch, NOT_NOW, between_ms);
      await expectCancelled(watch, name, pages);
      await watch.call('POST', '/api/_dev/battery', { mv: 4000 });
      await sleep(500);
    }
    watch.mustRun();
  });
}

async function menuAndDarkDisplay() {
  await onFreshWatch(SIM, checks)(async (dark, watch) => {
    await dark.settings(NEVER_DARK);
    await openPowerWhileRecording(watch);
    const underTheMenu = await ask(watch, 'power menu');
    await watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
    await sleep(OPENS_MS);
    const menu = await watch.picture('power menu, there');
    const upload = slowUpload(watch);
    await sleep(OPENS_MS);
    checks.check('power menu: new work leaves it on top', looksLike(await watch.picture('power menu, new work'), menu), 'another screen');
    await upload.finish();
    await watch.swipe(40, 380, 470, 380);
    await sleep(OPENS_MS);
    await expectCancelled(watch, 'power menu', underTheMenu);

    const inTheDark = await ask(watch, 'dark display');
    await watch.call('POST', '/api/display', { on: false });
    await sleep(OPENS_MS);
    const secondUpload = slowUpload(watch);
    await sleep(OPENS_MS);
    checks.check('dark display: new work leaves it dark', (await read(watch, '/api/_dev/display')).dark, 'it is lit');
    await secondUpload.finish();
    await watch.wake();
    await sleep(OPENS_MS);
    await expectCancelled(watch, 'dark display', inTheDark);
    watch.mustRun();
  });
}

const SCENES = {
  menuAndDarkDisplay,
  notNow: tappedTwiceOnTheLowBattery,
  stop: () => tappedTwiceOnTheAlarm('Stop', STOP),
  snooze: () => tappedTwiceOnTheAlarm('Snooze', SNOOZE),
};
for (const [name, scene] of Object.entries(SCENES)) {
  if (only.length && !only.includes(name)) continue;
  console.log(name);
  await scene();
}
checks.exit();
