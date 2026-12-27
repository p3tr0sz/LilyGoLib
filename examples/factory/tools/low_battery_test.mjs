#!/usr/bin/env node
// An almost empty battery, with a short countdown: the page over everything, what makes it go again, "Not now", what must wait
// (a file being written, a recording, an alarm), and that the watch switches off at the end but never by a reading that cannot be right.
//
//   node tools/low_battery_test.mjs <simulator binary> <port> [<folder for pictures> [<scene>...]]
// Not in run_checks.sh: needs a simulator.
import { request } from 'node:http';
import { Checks, looksLike, sleep } from './fresh_watch.mjs';
import { FACE_SLOT, FACE_SLOT_APP, onFreshWatch, onWatchThatHas } from './dark_watch.mjs';

const [program, port, pictures = null, ...only] = process.argv.slice(2);
const SIM = { program, port, pictures };
const checks = new Checks();
const onWatch = onFreshWatch(SIM, checks), onWatchWith = onWatchThatHas(SIM, checks);

const LOW = 3200, GOOD = 3500, NOT_RIGHT = 1200;
const TIMES = { read_every_ms: 200, countdown_ms: 6000, put_off_ms: 5000 };
const LONGER_THAN_ALL_MS = 9000;
const WITHIN_MS = 12000;                                // on a busy computer; it goes on as soon as it has changed
const ALERT = '[haptics] effect 15\n';
const STOP_BUTTON = [250, 340];                        // of the ring page
const CLOSE_BUTTON = [250, 340];                       // of a message
const LAST_SCREEN_MS = 1500;
const LONG_TIMEOUT_S = 60;                              // the last screen stays lit here, where the power never goes

// The lower slots of the face: the battery is in an upper one, and the time in the middle.
const lowerSlots = (picture) => picture.subarray(Math.floor(picture.length * 0.7));

let lastScreen = null;                                  // of warnsAndSwitchesOff, for what comes after it

class LowWatch {
  constructor(watch) { this.watch = watch; }

  // {shown, seconds_left, shutdowns, may_go_off}
  state = async () => (await this.watch.call('GET', '/api/_dev/battery')).json();
  battery = (mv, usb_mv = 0, more = {}) => this.watch.call('POST', '/api/_dev/battery', { mv, usb_mv, ...more });
  begin = (mv, usb_mv = 0, times = {}) => this.watch.call('POST', '/api/_dev/battery', { mv, usb_mv, ...TIMES, ...times });
  alerts = () => this.watch.printed().split(ALERT).length - 1;

  async until(what) {
    for (const end = Date.now() + WITHIN_MS; Date.now() < end; await sleep(50)) if (what(await this.state())) return true;
    return false;
  }

  async expect(name, what) {
    const is = await this.until(what);
    checks.check(name, is, JSON.stringify(await this.state()));
  }
  expectWarning = (when) => this.expect(`${when}: the page is there`, ({ shown }) => shown);
  expectNoWarning = (when) => this.expect(`${when}: the page is gone`, ({ shown }) => !shown);

  async expectStays(name, ms, what) {
    for (const end = Date.now() + ms; Date.now() < end; await sleep(100)) {
      const state = await this.state();
      if (!what(state)) return checks.check(name, false, JSON.stringify(state));
    }
    return checks.check(name, true);
  }

  // The button is as wide as the page and lies at its lower edge.
  async notNow() {
    const { width, height } = await this.size();
    await this.watch.tap(width / 2, height * 0.87);
  }

  async size() {
    const { headers } = await this.watch.call('GET', '/api/screen?format=rgb565');
    return { width: +headers.get('x-width'), height: +headers.get('x-height') };
  }
}

async function warnsAndSwitchesOff() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await dark.settings({ screen_timeout_s: LONG_TIMEOUT_S });
    const face = await watch.picture('face');
    const alertsBefore = low.alerts();
    await low.begin(LOW, 0, { put_off_ms: 60000 });      // or the page is there again before the end of this
    await low.expectWarning('low without USB');
    const page = await watch.picture('warning');
    checks.check('the page covers the face', !looksLike(page, face), 'the screen is as before');
    const { seconds_left: before } = await low.state();
    await low.expect('it counts down', ({ seconds_left: left }) => left < before);
    checks.check('it has vibrated once', low.alerts() - alertsBefore === 1, `${low.alerts() - alertsBefore} times`);
    await low.expect('then the watch switches off, once', ({ shutdowns }) => shutdowns === 1);
    await sleep(LAST_SCREEN_MS);
    const last = lastScreen = await watch.picture('last screen');
    checks.check('the last screen is there', !looksLike(last, page) && !looksLike(last, face), 'the page or the face is');
    checks.check('...and can be seen', !(await dark.isBlack('last screen')), 'it is black');
    await low.expectStays('...and the page is not, nor does it switch off again', 3000, ({ shown, shutdowns }) => !shown && shutdowns === 1);
    watch.mustRun();
  });
}

async function goesByItself() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    for (const [when, mv, usb] of [['USB comes', LOW, 5000], ['the voltage is good again', GOOD, 0],
      ['the gauge does not answer', 0, 0], ['the voltage cannot be right', NOT_RIGHT, 0]]) {
      await low.begin(LOW);
      await low.expectWarning(`before ${when}`);
      await low.battery(mv, usb);
      await low.expectNoWarning(when);
      await low.expectStays(`${when}: nothing more happens`, LONGER_THAN_ALL_MS, ({ shown, shutdowns }) => !shown && shutdowns === 0);
    }
  });
}

async function putOff() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    const face = await watch.picture('face before');
    await low.begin(LOW, 0, { put_off_ms: 4000, countdown_ms: 30000 });
    await low.expectWarning('before "Not now"');
    await low.notNow();
    await low.expectNoWarning('"Not now"');
    const start = Date.now();
    checks.check('"Not now": the face is there again', looksLike(lowerSlots(await watch.picture('after not now')), lowerSlots(face)), 'another screen');
    await low.expectWarning('later, still low');
    const waited = Date.now() - start;
    checks.check('...but not before its time', waited > 3000, `after ${waited} ms`);
    checks.check('nothing was switched off', (await low.state()).shutdowns === 0, 'it was');
  });
}

// As the pager's chip when USB comes at the last moment.
async function refusedByTheChip() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await dark.settings({ screen_timeout_s: LONG_TIMEOUT_S });
    const face = lowerSlots(await watch.picture('face before the refusal'));
    await low.begin(LOW, 0, { refuse_shutdown: true, countdown_ms: 1000, put_off_ms: 6000 });
    await low.expectWarning('before the refusal');
    await low.expectNoWarning('refused');
    await sleep(LAST_SCREEN_MS);
    checks.check('refused: a message says so', (await watch.resources()).message_open, 'none is open');
    await watch.tap(...CLOSE_BUTTON);
    await sleep(LAST_SCREEN_MS);
    checks.check('refused: the face is there again', looksLike(lowerSlots(await watch.picture('refused')), face), 'another screen');
    checks.check('refused: it is lit', (await dark.display()).backlight > 0, 'it is dark');
    await low.expectWarning('later, after the refusal');
  });
}

async function neverByAWrongReading() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    for (const [name, mv, usb, more] of [['no answer', 0, 0], ['a voltage that cannot be right', NOT_RIGHT, 0], ['low, but with USB', LOW, 5000],
      ['no battery, but a voltage', LOW, 0, { missing: true }]]) {
      await low.begin(mv, usb, more);
      await low.expectStays(`${name}: no warning, no end`, LONGER_THAN_ALL_MS, ({ shown, shutdowns }) => !shown && shutdowns === 0);
    }
  });
}

async function lightsADarkApp() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await dark.open('Stopwatch');
    await dark.expectDark('the app');
    await low.begin(LOW, 0, { countdown_ms: 60000 });
    await low.expectWarning('over the dark app');
    await dark.expectLitAtOnce('over the dark app');
    await dark.expectStaysLit('as long as the page is there');
    await low.notNow();
    await low.expectNoWarning('"Not now" over the app');
    await dark.expectApp('"Not now" over the app', 'Stopwatch');
  });
}

async function isLitAgainWhenTheDesktopDarkensIt() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await low.begin(LOW, 0, { refuse_shutdown: true, put_off_ms: 60000 });
    await low.expectWarning('before the desktop darkens the display');
    await dark.switchOff();
    await dark.expectLitAtOnce('darkened by the desktop, the page');
    checks.check('...and it is there', (await low.state()).shown, 'it is gone');
    await low.until(({ seconds_left: left }) => left <= 1);
    await dark.switchOff();
    await low.expectNoWarning('darkened again, then refused');
    await sleep(LAST_SCREEN_MS);
    await dark.expectLit('darkened again, then refused');
  });
}

// A person has to see that it was the battery.
async function itsOwnPicture() {
  await onWatch(async (dark, watch) => {
    await dark.settings({ screen_timeout_s: LONG_TIMEOUT_S });
    await watch.launch('Power');
    await sleep(LAST_SCREEN_MS);
    await watch.hold(200, 110);
    await sleep(3000);
    checks.check('the last screen of "Power off" is there', (await new LowWatch(watch).state()).shutdowns === 1 && !(await dark.isBlack('Power off')), 'it is not');
    checks.check('the last screen has another picture than that of "Power off"',
      lastScreen && !looksLike(await watch.picture('last screen of Power off'), lastScreen), 'the same one');
  });
}

async function noMemoryForThePage() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    const psram = (bytes) => watch.call('POST', '/api/_dev/memory', { free: 100000, largest: 60000, psram: bytes });
    await psram(20000);
    await low.begin(LOW, 0, { countdown_ms: 2000, put_off_ms: 3000 });
    await low.expectStays('no memory for the page: the watch stays on', LONGER_THAN_ALL_MS, ({ shown, shutdowns }) => !shown && shutdowns === 0);
    await psram(4000000);
    await low.expectWarning('with memory again, without a new start');
    await low.expect('...and the watch switches off', ({ shutdowns }) => shutdowns === 1);
  });
}

async function liesOverAMessage() {
  await onWatch(async (dark, watch) => {
    await dark.settings({ screen_timeout_s: LONG_TIMEOUT_S });
    const low = new LowWatch(watch);
    await low.begin(LOW, 0, { countdown_ms: 60000, put_off_ms: 60000 });
    await low.expectWarning('before the message');
    const page = await watch.picture('before the message');
    await dark.notify('Hello');
    await dark.expectMessage('while the page is there', 5);
    await sleep(600);
    const isBlackNow = looksLike((await watch.picture('with a message below')).subarray(0, 20000), page.subarray(0, 20000));
    checks.check('the page lies over the message', isBlackNow, 'something else is there');
    await low.notNow();
    await low.expectNoWarning('"Not now" over the message');
    checks.check('the message is still open', (await watch.resources()).message_open, 'it is gone');
    await low.begin(LOW, 0, { countdown_ms: 1000 });
    await low.expect('over the message the watch switches off', ({ shutdowns }) => shutdowns === 1);
    await sleep(LAST_SCREEN_MS);
    checks.check('the last screen lies over the message', lastScreen && looksLike(await watch.picture('last screen over a message'), lastScreen),
      'another screen than without one');
  });
}

// Sends half of a file, and the rest when it is told to.
function slowUpload(watch, cookie) {
  const half = Buffer.alloc(1000, 'a');
  const upload = request(`${watch.base}/api/files/content?path=/sd/slow.txt`, { method: 'PUT', headers: { cookie, 'content-length': 2000 } });
  const answered = new Promise((done, failed) => {
    upload.on('response', (answer) => { answer.resume(); done(answer.statusCode); });
    upload.on('error', failed);
  });
  upload.write(half);
  return { finish: () => { upload.end(half); return answered; } };
}

async function waitsForAFile() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    const upload = slowUpload(watch, watch.cookie());
    await sleep(300);
    await low.begin(LOW, 0, { countdown_ms: 2000 });
    await low.expectWarning('while a file is written');
    await watch.picture('waits for a file');
    await low.expectStays('...and it waits', 5000, ({ shown, seconds_left: left, shutdowns }) => shown && left === 2 && shutdowns === 0);
    const status = await upload.finish();
    checks.check('the file is written', status === 200, status);
    await low.expect('then the watch switches off', ({ shutdowns }) => shutdowns === 1);
  });
}

// It ends by itself. Until then its file has no name yet, and no length in its header.
async function waitsForARecording() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await watch.call('POST', '/api/recorder/start', { path: '/sd/low.wav', max_s: 10 });
    await low.begin(LOW, 0, { countdown_ms: 2000 });
    await low.expectWarning('while the desktop records');
    await low.expectStays('...and it waits', 4000, ({ shown, seconds_left: left, shutdowns }) => shown && left === 2 && shutdowns === 0);
    await low.expect('then the watch switches off', ({ shutdowns }) => shutdowns === 1);
    const wav = Buffer.from(await (await watch.call('GET', '/api/files/content?path=/sd/low.wav')).arrayBuffer());
    checks.check('the recording is whole', wav.length > 44 && wav.readUInt32LE(40) === wav.length - 44, `${wav.length} bytes`);
  });
}

// The voltage at the USB port is its own then.
async function givesPowerOut() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    await low.begin(LOW, 0, { gives_power_out: true });
    await low.expectWarning('a watch that gives power out');
    await low.expect('...and it switches off', ({ shutdowns }) => shutdowns === 1);
  });
}

// Whoever writes keeps the watch on, and not a moment longer. A copy is slow on a slow card.
async function whoKeepsItOn() {
  await onWatch(async (dark, watch) => {
    const low = new LowWatch(watch);
    const isHeld = ({ may_go_off: isFree }) => !isFree, isFree = ({ may_go_off: free }) => free;
    checks.check('nobody writes: it may go off', isFree(await low.state()), 'it may not');

    await watch.call('POST', '/api/files/mkdir', { path: '/sd/copied' });
    await watch.call('POST', '/api/_dev/parts', { card_ms: 700 });
    const copy = watch.call('POST', '/api/files/copy', { from: '/sd/web/index.html', to: '/sd/copied/index.html' });
    await low.expect('a copy keeps it on', isHeld);
    await copy;
    await watch.call('POST', '/api/_dev/parts', { card_ms: 0 });
    await low.expect('...until it is done', isFree);

    await watch.call('POST', '/api/_dev/link', { rx: { name: 'a.bin', size: 1 }, slow: true });
    await low.expect('a file from another watch keeps it on', isHeld);
    await low.expect('...until it is there', isFree);

    await watch.call('POST', '/api/_dev/parts', { mic_silent_ms: 10000 });
    await watch.call('POST', '/api/recorder/start', { path: '/sd/silent.wav', max_s: 1 });
    await low.expect('a recording keeps it on', isHeld);
    const start = Date.now();
    await low.expect('...until its time is up', isFree);
    const seconds = (Date.now() - start) / 1000;
    checks.check('...also when the microphone delivers nothing', seconds < 8, `after ${seconds} s`);
  });
}

// The dim clock is there after a minute without a request. A finger rests on it when a page comes over it, and is lifted while
// that is there: what is below must be the face then.
const DIM_CLOCK = 2, DIM_AFTER_S = 65, REST_MS = 6000;
async function fingerOnTheDimClock(name, settings, comes) {
  await onWatchWith({ screen_timeout_s: DIM_AFTER_S, watch_lock_mode: DIM_CLOCK, ...settings }, async (dark, watch) => {
    const low = new LowWatch(watch);
    await watch.wake();
    const face = lowerSlots(await watch.picture(`${name} face`));
    await sleep((DIM_AFTER_S + 3) * 1000);
    checks.check(`${name}: the dim clock is there`, !looksLike(lowerSlots(await watch.picture(`${name} dim clock`)), face), 'it is the face');
    await comes(low, () => watch.call('POST', '/api/_dev/swipe', { x: 250, y: 200, via_x: 250, via_y: 195, x2: 250, y2: 180, rest_ms: REST_MS }));
    await sleep(1000);
    checks.check(`${name}: then the face is there`, looksLike(lowerSlots(await watch.picture(`${name} after`)), face), 'it is not');
    await dark.tap(...FACE_SLOT);
    await dark.expectApp(`${name}: a slot of the face opens its app`, FACE_SLOT_APP);
  });
}

const underAFinger = () => fingerOnTheDimClock('low battery under a finger', {}, async (low, rest) => {
  await rest();
  await sleep(500);
  await low.begin(LOW, 0, { countdown_ms: 60000 });
  await low.expectWarning('a finger on the dim clock');
  await sleep(REST_MS);
  await low.battery(GOOD);
  await low.expectNoWarning('the finger is lifted, the battery is good');
});

// The ring page comes over the dim clock in the same way.
async function alarmUnderAFinger() {
  const due = new Date(Date.now() + 140_000);
  const alarms = [{ flags: 3, hour: due.getHours(), minute: due.getMinutes(), days: 0 }];
  await fingerOnTheDimClock('alarm under a finger', { alarms }, async (low, rest) => {
    while (Date.now() < due.setSeconds(0, 0) - 2000) await sleep(200);
    await rest();
    await sleep(REST_MS + 1000);
    checks.check('the alarm rings', low.alerts() > 0, 'it does not');
    await low.watch.picture('alarm over the dim clock');
    await low.watch.tap(...STOP_BUTTON);
  });
}

// An alarm in the next minute, or the one after when that is too close.
async function anAlarmGoesFirst() {
  const due = new Date(Date.now() + 80_000);
  await onWatchWith({ alarms: [{ flags: 3, hour: due.getHours(), minute: due.getMinutes(), days: 0 }] }, async (dark, watch) => {
    const low = new LowWatch(watch);
    while (Date.now() < due.setSeconds(0, 0) - 5000) await sleep(200);
    await low.begin(LOW, 0, { countdown_ms: 15000 });
    await low.expectWarning('before the alarm');
    for (const end = Date.now() + WITHIN_MS; low.alerts() < 2 && Date.now() < end;) await sleep(100);
    checks.check('the alarm rings', low.alerts() >= 2, 'only the page has vibrated');
    await sleep(500);
    const { seconds_left: left } = await low.state();
    await watch.picture('alarm over the warning');
    await low.expectStays('while the alarm rings the countdown stands', 4000, ({ seconds_left: now, shutdowns }) => now === left && shutdowns === 0);
    await watch.tap(...STOP_BUTTON);
    await sleep(1500);
    const rung = low.alerts();
    await low.expectStays('"Stop" was in reach: the page of the battery is below, and counts on', 3000, ({ shown }) => shown);
    checks.check('...and the alarm is silent', low.alerts() === rung, 'it vibrates');
    checks.check('...and the countdown went on', (await low.state()).seconds_left < left, 'it stands');
  });
}

const SCENES = { warnsAndSwitchesOff, goesByItself, putOff, refusedByTheChip, neverByAWrongReading, lightsADarkApp, isLitAgainWhenTheDesktopDarkensIt, itsOwnPicture,
  noMemoryForThePage, liesOverAMessage, waitsForAFile, waitsForARecording, whoKeepsItOn, givesPowerOut, underAFinger, alarmUnderAFinger, anAlarmGoesFirst };
for (const [name, scene] of Object.entries(SCENES)) {
  if (only.length && !only.includes(name)) continue;
  console.log(name);
  await scene();
}
checks.exit();
