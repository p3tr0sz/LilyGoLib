// For dark_app_test.mjs: a dark display, and what lights it again. That presses nothing.
import { FACE_SLOT, FACE_SLOT_APP, LEVEL_OF, SAVED_PERCENT, SHADE_SLIDER_Y, START_BUTTON } from './dark_watch.mjs';
import { looksLike, sleep } from './fresh_watch.mjs';

const WIDTH = 502, EDGE_ROWS = 20, BETWEEN_THE_SLOTS = [200, 300];
const HANDLE_PIXELS = 400;                             // at the lower edge of the face, for the list
const PART_OF_A_SWIPE_MS = 170;                        // of 350
const SLEEP_BUTTON = [250, 205];                       // of the power menu

async function touchesOverAStopwatch(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchRuns('started');
  await dark.expectDark('nobody touches the stopwatch');
  dark.check('dark: the simulator shows black', await dark.isBlack('dark stopwatch'), 'something is on the screen');

  for (const [name, touch] of [
    ['a tap on its button', () => watch.tap(...START_BUTTON)],
    ['a finger that stays on its button', () => watch.call('POST', '/api/input', { type: 'long', x: START_BUTTON[0], y: START_BUTTON[1] })],
    ['a back swipe', () => dark.backSwipe()],
  ]) {
    await dark.expectDark(`before ${name}`);
    await touch();
    await dark.expectFadedIn(name);
    await sleep(900);                                  // the finger is up again
    await dark.expectApp(name, 'Stopwatch');
    await dark.expectStopwatchRuns(name);
  }
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchStands('the next tap stops it');
  await dark.backSwipe();
  await sleep(1000);
  await dark.expectApp('the next back swipe', '');
}

async function lightFromTheDesktop(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  for (const [name, level, method, path, body] of [
    ['brightness in the settings', LEVEL_OF(40), 'PATCH', '/api/settings', { brightness: 40 }],
    ['brightness of the display', LEVEL_OF(50), 'POST', '/api/display', { brightness: 50 }],
    ['the display switched on', LEVEL_OF(40), 'POST', '/api/display', { on: true }],
    ['the wake button', LEVEL_OF(40), 'POST', '/api/input', { type: 'button', name: 'wake' }],
  ]) {
    await dark.expectDark(`before ${name}`);
    await watch.call(method, path, body);
    await dark.expectLitAtOnce(name, level);
    dark.check(`${name}: the picture is there`, !(await dark.isBlack(name)), 'the screen is black');
    await dark.expectStopwatchRuns(name);
  }
  await dark.expectDark('at the chosen level');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('the chosen level comes back with a touch', LEVEL_OF(40));

  await dark.expectDark('before a new timeout');
  await dark.settings({ screen_timeout_s: 0 });
  await dark.expectStaysDark('a new timeout alone');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('a touch after it', LEVEL_OF(40));
  await dark.expectStaysLit('a timeout of 0');
}

async function switchedOffByTheDesktop(dark, watch) {
  await dark.settings({ screen_timeout_s: 0 });
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.switchOff();
  await dark.expectDark('switched off over an app');
  await dark.expectStaysDark('switched off, with a timeout of 0');
  await watch.tap(...START_BUTTON);
  await dark.expectLit('a touch after it was switched off');
  await dark.expectStopwatchRuns('a touch after it was switched off');
  await watch.call('POST', '/api/display', { on: false, brightness: 30 });
  await dark.expectLit('switched off with a brightness', LEVEL_OF(30));
  await dark.settings({ brightness: SAVED_PERCENT });

  await dark.backSwipe();
  await sleep(1000);
  await dark.open('Music Eyes');
  await dark.switchOff();
  await dark.expectDark('switched off over an app that stays lit');
  await dark.expectStaysDark('switched off over an app that stays lit');
  await watch.tap(250, 200);
  await dark.expectLit('a touch over an app that stays lit');
}

async function darkFace(dark, watch) {
  for (const [name, goDark] of [['after the timeout', () => {}], ['switched off', dark.switchOff]]) {
    await goDark();
    await dark.expectDark(`face ${name}`);
    await watch.tap(...FACE_SLOT);
    await dark.expectLit(`face ${name}, a short tap on an app`);
    await sleep(700);
    await dark.expectApp(`face ${name}, a short tap on an app`, '');
  }
  await dark.tap(...FACE_SLOT);
  await dark.expectApp('the next tap', FACE_SLOT_APP);
}

// The same drags as they are meant, over the place of an app: they open the list or the shade, or nothing.
async function dragFromAnAppOnTheFace(dark, watch) {
  await dark.settings({ screen_timeout_s: 0 });
  const [x, y] = FACE_SLOT;
  for (const [name, dy] of [['a long drag up', -240], ['a short drag up', -40], ['a short drag down', 40]]) {
    await watch.swipe(x, y, x, y + dy);
    await sleep(1500);
    await dark.expectApp(`${name} from an app of the face`, '');
    if (Math.abs(dy) > 100) await dark.backSwipe();
    await sleep(1000);
  }
  await dark.tap(x, y);
  await dark.expectApp('a tap on it', FACE_SLOT_APP);
}

// The simulator never sleeps for good, so it does what a watch does that could not.
async function deepSleepThatFails(dark, watch) {
  await dark.settings({ screen_timeout_s: 0 });
  await dark.open('Stopwatch');
  await watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
  await sleep(500);
  await watch.picture('power menu');
  await watch.hold(...SLEEP_BUTTON);
  await watch.picture('after sleep');
  await dark.expectLit('it could not sleep');
  await dark.tap(...START_BUTTON);
  await dark.expectStopwatchRuns('it could not sleep, a touch');
}

// The face is black at both ends of the screen, but for the handle; the list and the shade are not.
function isFaceBare(picture, edge) {
  const size = WIDTH * 2 * EDGE_ROWS, rows = edge === 'lower' ? picture.subarray(-size) : picture.subarray(0, size);
  let drawn = 0;
  for (let y = 0; y < EDGE_ROWS; y++) {
    for (let x = BETWEEN_THE_SLOTS[0]; x < BETWEEN_THE_SLOTS[1]; x++) if (rows.readUInt16LE((y * WIDTH + x) * 2)) drawn++;
  }
  return drawn < HANDLE_PIXELS;
}

async function switchedOffDuringADrag(dark, watch) {
  await dark.settings({ screen_timeout_s: 0 });
  const cutOff = async (...drag) => {
    await watch.swipe(...drag);
    await sleep(PART_OF_A_SWIPE_MS);
    await dark.switchOff();
    await sleep(800);
    await dark.tap(5, 200);
  };
  for (const [name, edge, from, to] of [['list', 'lower', 380, 100], ['shade', 'upper', 60, 340]]) {
    await cutOff(250, from, 250, to);
    dark.check(`the ${name} half open: it is gone again`, isFaceBare(await watch.picture(`${name} cut off`), edge), 'it lies over the face');
    await dark.tap(...FACE_SLOT);
    await dark.expectApp(`the ${name} half open: the next tap acts on the face`, FACE_SLOT_APP);
    await dark.backSwipe();
    await sleep(1000);
  }
  await dark.openShade();
  await cutOff(300, SHADE_SLIDER_Y, 100, SHADE_SLIDER_Y);
  const { backlight } = await dark.display(), saved = await dark.savedPercent();
  dark.check('the slider of the shade: it was moved', backlight < LEVEL_OF(55), `the level is ${backlight}, it was ${LEVEL_OF(60)}`);
  dark.check('the slider of the shade: what is lit is saved', Math.abs(LEVEL_OF(saved) - backlight) <= 3, `${saved} % is saved, the level is ${backlight}`);
  await dark.backSwipe();
  await sleep(1000);

  await dark.open(FACE_SLOT_APP);
  const page = await watch.picture('page');
  await cutOff(40, 270, 470, 270);
  await dark.expectApp('a page half swiped away', FACE_SLOT_APP);
  dark.check('a page half swiped away: it is back', looksLike(await watch.picture('page cut off'), page), 'it is not as before');
}

// The one app that listens to the button of the watch: a press shows the next picture, a long one closes it.
async function buttonOverDisplayTest(dark, watch) {
  const CAPTION_IS_GONE_MS = 2500;
  const picture = async (name) => { await sleep(CAPTION_IS_GONE_MS); return watch.picture(name); };
  await dark.open('Display Test');
  await dark.pressButton('click');
  const second = await picture('second picture');
  for (const press of ['click', 'long']) {
    await dark.switchOff();
    await dark.expectDark(`before the button, ${press}`);
    await dark.pressButton(press);
    await dark.expectLit(`the button, ${press}`);
    await dark.expectApp(`the button, ${press}`, 'Display Test');
    dark.check(`the button, ${press}: still the same picture`, looksLike(await picture(`button ${press}`), second), 'it is another one');
  }
  await dark.pressButton('click');
  dark.check('the next press shows the next picture', !looksLike(await picture('third picture'), second), 'it is the same');
  await dark.pressButton('long');
  await sleep(1000);
  await dark.expectApp('the next long press closes it', '');
}

export const TOUCH_SCENES = { touchesOverAStopwatch, lightFromTheDesktop, switchedOffByTheDesktop, darkFace,
  switchedOffDuringADrag, dragFromAnAppOnTheFace, buttonOverDisplayTest, deepSleepThatFails };
