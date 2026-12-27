// A watch in the simulator whose display goes dark after two seconds, for the scenes of dark_app_test.mjs: what its
// backlight does, and what a person sees.
import { readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { looksLike, makeCard, sleep, withFreshWatch, withWatchOn } from './fresh_watch.mjs';

export const TIMEOUT_S = 2;
const LOOK_EVERY_MS = 100;
const CHANGES_WITHIN_MS = 8000;                        // on a busy computer; it goes on as soon as it has changed
const LONGER_THAN_THE_TIMEOUT_MS = TIMEOUT_S * 1000 + 1500;
const DIM_GREEN = 32;                                  // of 63: the hint on the black screen is darker, digits are not
export const DIMMEST_LEVEL = 10, DIM_CLOCK_LEVEL = 1;  // services/display/display.h
export const LEVEL_OF = (percent) => DIMMEST_LEVEL + Math.floor((255 - DIMMEST_LEVEL) * percent / 100);
export const SAVED_PERCENT = 60, SAVED_LEVEL = LEVEL_OF(SAVED_PERCENT);   // what a scene starts with and goes back to
const PAGE_OPENS_MS = 1200;
const STARTS_MS = 1500;
export const START_BUTTON = [323, 217];                // of the stopwatch
export const ONLY_BUTTON = [250, 340];                 // of a message
export const SHADE_SLIDER_Y = 130;
export const FACE_SLOT = [420, 338], FACE_SLOT_APP = 'Settings';

export class DarkWatch {
  constructor(watch, checks) {
    this.watch = watch;
    this.checks = checks;
  }

  check = (name, ok, detail) => this.checks.check(name, ok, detail);

  // {dark, backlight, has_faded_in, may_go_dark}
  display = async () => (await this.watch.call('GET', '/api/_dev/display')).json();
  settings = (changes) => this.watch.call('PATCH', '/api/settings', changes);
  notify = (title) => this.watch.call('POST', '/api/notify', { title, vibrate: false });
  switchOff = () => this.watch.call('POST', '/api/display', { on: false });
  openShade = async () => { await this.watch.swipe(250, 60, 250, 380); await sleep(PAGE_OPENS_MS); };
  savedPercent = async () => (await (await this.watch.call('GET', '/api/settings')).json()).brightness;
  pressButton = (press) => this.watch.call('POST', '/api/_dev/button', { press });
  backSwipe = () => this.watch.swipe(40, 270, 470, 270);
  closeFromOutside = () => this.watch.call('POST', '/api/_dev/close');

  async open(app) {
    await this.watch.launch(app);
    await sleep(PAGE_OPENS_MS);
  }

  async tap(x, y) {
    await this.watch.tap(x, y);
    await sleep(PAGE_OPENS_MS);
  }

  async #becomes(what) {
    for (const end = Date.now() + CHANGES_WITHIN_MS; Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      if (what(await this.display())) return true;
    }
    return false;
  }

  async expectDark(when) {
    const isDark = await this.#becomes(({ dark }) => dark);
    const { backlight } = await this.display();
    this.check(`${when}: dark`, isDark && backlight === 0, `dark ${isDark}, backlight ${backlight}`);
  }

  // Without waiting longer than a person would: the shell looks every 200 ms.
  async expectLit(when, level = SAVED_LEVEL) {
    const isLit = await this.#becomes(({ dark, backlight }) => !dark && backlight > 0);     // a watch that sleeps is neither
    const { backlight } = await this.display();
    this.check(`${when}: lit`, isLit && backlight === level, `backlight ${backlight}, not ${level}`);
  }

  // For what has to be seen or was asked for elsewhere: the fade takes more than a second on the watch.
  async expectLitAtOnce(when, level = SAVED_LEVEL) {
    await this.expectLit(when, level);
    this.check(`${when}: without a fade`, !(await this.display()).has_faded_in, 'it faded in');
  }

  async expectFadedIn(when, level = SAVED_LEVEL) {
    await this.expectLit(when, level);
    this.check(`${when}: with a fade`, (await this.display()).has_faded_in, 'it was lit at once');
  }

  async #stays(dark, when) {
    for (const end = Date.now() + LONGER_THAN_THE_TIMEOUT_MS; Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      if ((await this.display()).dark !== dark) return this.check(when, false, `it is ${dark ? 'lit' : 'dark'}`);
    }
    return this.check(when, true);
  }

  expectStaysLit = (when) => this.#stays(false, `${when}: stays lit`);
  expectStaysDark = (when) => this.#stays(true, `${when}: stays dark`);

  // An app that is being closed has its time to go.
  async expectApp(when, app) {
    let open = await this.watch.openApp();
    for (const end = Date.now() + CHANGES_WITHIN_MS; open !== app && Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      open = await this.watch.openApp();
    }
    this.check(`${when}: ${app || 'no app'} is open`, open === app, `"${open}" is`);
  }

  // Nobody has touched the watch: what kept it lit has gone by itself, and there is the whole timeout to read what it says
  // now. How long it was lit is counted from when the shell could have put it out.
  async expectWholeTimeout(when, seconds) {
    await this.#becomes(({ may_go_dark: isFree }) => isFree);
    const start = Date.now();
    await this.expectDark(when);
    const litFor = (Date.now() - start) / 1000;
    this.check(`${when}: after the whole timeout`, litFor > seconds - 1 && litFor < seconds + 2, `lit for ${litFor} s of ${seconds} s`);
  }

  // Within so many seconds: some come long after what they tell about.
  async expectMessage(when, seconds) {
    let isOpen = false;
    for (const end = Date.now() + seconds * 1000; !isOpen && Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      isOpen = (await this.watch.resources()).message_open;
    }
    this.check(`${when}: a message is open`, isOpen, `none within ${seconds} s`);
  }

  async isBlack(name) {
    const picture = await this.watch.picture(name);
    for (let i = 0; i < picture.length; i += 2) if ((picture.readUInt16LE(i) >> 5 & 63) > DIM_GREEN) return false;
    return true;
  }

  async #moves(name) {
    const before = await this.watch.picture(name);
    await sleep(400);
    return !looksLike(await this.watch.picture(`${name} later`), before);
  }

  async expectStopwatchRuns(when) {
    this.check(`${when}: the time runs`, await this.#moves(when), 'it stands still');
  }

  async expectStopwatchStands(when) {
    this.check(`${when}: the time stands`, !(await this.#moves(when)), 'it runs');
  }
}

export const onFreshWatch = (simulator, checks) => (work) => withFreshWatch(simulator, async (watch) => {
  await sleep(STARTS_MS);
  await watch.wake();
  const dark = new DarkWatch(watch, checks);
  await dark.settings({ brightness: SAVED_PERCENT, screen_timeout_s: TIMEOUT_S });
  await work(dark, watch);
});

// A watch that starts with other settings than those of the test card.
export const onWatchThatHas = (simulator, checks) => async (settings, work) => {
  const card = makeCard(), file = join(card, 'sim_flash/config/settings.json');
  writeFileSync(file, JSON.stringify({ ...JSON.parse(readFileSync(file, 'utf8')), brightness: SAVED_LEVEL, ...settings }));
  try {
    await withWatchOn(card, simulator, async (watch) => {
      await sleep(STARTS_MS);
      await work(new DarkWatch(watch, checks), watch);
    });
  } finally {
    rmSync(card, { recursive: true, force: true });
  }
};
