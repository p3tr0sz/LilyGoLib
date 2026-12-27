// A watch in the simulator whose display goes dark after two seconds, for dark_app_test.mjs: what its backlight does, and
// what a person sees.
import { looksLike, sleep } from './fresh_watch.mjs';

export const TIMEOUT_S = 2;
const LOOK_EVERY_MS = 100;
const CHANGES_WITHIN_MS = 8000;                        // on a busy computer; it goes on as soon as it has changed
const LONGER_THAN_THE_TIMEOUT_MS = TIMEOUT_S * 1000 + 1500;
const DIM_GREEN = 32;                                  // of 63: the hint on the black screen is darker, digits are not
export const LEVEL_OF = (percent) => Math.floor(255 * percent / 100);
export const SAVED_LEVEL = 153;                        // make_test_card.sh
const PAGE_OPENS_MS = 1200;

export class DarkWatch {
  constructor(watch, checks) {
    this.watch = watch;
    this.checks = checks;
  }

  // {dark, backlight, has_faded_in, may_go_dark}
  display = async () => (await this.watch.call('GET', '/api/_dev/display')).json();
  settings = (changes) => this.watch.call('PATCH', '/api/settings', changes);
  notify = (title) => this.watch.call('POST', '/api/notify', { title, vibrate: false });
  switchOff = () => this.watch.call('POST', '/api/display', { on: false });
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

  async #becomes(dark) {
    for (const end = Date.now() + CHANGES_WITHIN_MS; Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      if ((await this.display()).dark === dark) return true;
    }
    return false;
  }

  async expectDark(when) {
    const isDark = await this.#becomes(true);
    const { backlight } = await this.display();
    this.checks.check(`${when}: dark`, isDark && backlight === 0, `dark ${isDark}, backlight ${backlight}`);
  }

  // Without waiting longer than a person would: the shell looks every 200 ms.
  async expectLit(when, level = SAVED_LEVEL) {
    const isLit = await this.#becomes(false);
    const { backlight } = await this.display();
    this.checks.check(`${when}: lit`, isLit && backlight === level, `lit ${isLit}, backlight ${backlight}, not ${level}`);
  }

  // For what has to be seen or was asked for elsewhere: the fade takes more than a second on the watch.
  async expectLitAtOnce(when, level = SAVED_LEVEL) {
    await this.expectLit(when, level);
    this.checks.check(`${when}: without a fade`, !(await this.display()).has_faded_in, 'it faded in');
  }

  async expectFadedIn(when, level = SAVED_LEVEL) {
    await this.expectLit(when, level);
    this.checks.check(`${when}: with a fade`, (await this.display()).has_faded_in, 'it was lit at once');
  }

  async #stays(dark, when) {
    for (const end = Date.now() + LONGER_THAN_THE_TIMEOUT_MS; Date.now() < end; await sleep(LOOK_EVERY_MS)) {
      if ((await this.display()).dark !== dark) return this.checks.check(when, false, `it is ${dark ? 'lit' : 'dark'}`);
    }
    return this.checks.check(when, true);
  }

  expectStaysLit = (when) => this.#stays(false, `${when}: stays lit`);
  expectStaysDark = (when) => this.#stays(true, `${when}: stays dark`);

  async expectApp(when, app) {
    const open = await this.watch.openApp();
    this.checks.check(`${when}: ${app || 'no app'} is open`, open === app, `"${open}" is`);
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
    this.checks.check(`${when}: the time runs`, await this.#moves(when), 'it stands still');
  }

  async expectStopwatchStands(when) {
    this.checks.check(`${when}: the time stands`, !(await this.#moves(when)), 'it runs');
  }
}
