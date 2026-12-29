#!/usr/bin/env node
// The app in the shell, on the simulator of the watch: finger and button, a message over it that must not take the light
// away, pages of the shell over it that the button is for nobody under, every way out, and that nothing is left after many rounds.
//
//   node apps/display-test/tests/display_test_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { ONLY_BUTTON, onFreshWatch } from '../../../tools/dark_watch.mjs';
import { Checks, looksLike, sleep } from '../../../tools/fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const APP = 'Display Test';
const NAME_IS_GONE_MS = 2500;
const ROUNDS = 20;
const MIDDLE = [250, 150];
const PAGE_OPENS_MS = 1500, WARNS_WITHIN_MS = 12000;
const BUTTONS_ARE_FREE_AGAIN_MS = 1000;

const checks = new Checks();
const onWatch = onFreshWatch({ program, port, pictures }, checks);

async function pictureAlone(watch, name) {
  await sleep(NAME_IS_GONE_MS);
  return watch.picture(name);
}

async function goesThroughThePictures(dark, watch) {
  await dark.open(APP);
  const named = await watch.picture('first with its name');
  const first = await pictureAlone(watch, 'first');
  checks.check('the name of the picture goes', !looksLike(named, first), 'it is still there');
  await watch.hold(...MIDDLE);
  const last = await pictureAlone(watch, 'last');
  checks.check('a hold on the first picture shows the last one', !looksLike(last, first), 'the picture is the same');
  await watch.tap(...MIDDLE);
  checks.check('a tap on the last one shows the first', looksLike(await pictureAlone(watch, 'first again'), first), 'it is another one');
  await dark.pressButton('click');
  await dark.pressButton('click');
  const third = await pictureAlone(watch, 'third');
  await watch.hold(...MIDDLE);
  await watch.tap(...MIDDLE);
  checks.check('two presses of the button are two pictures', looksLike(await pictureAlone(watch, 'third again'), third)
    && !looksLike(third, first), 'they are not');
  await dark.pressButton('double');
  checks.check('a double press changes nothing', looksLike(await pictureAlone(watch, 'third, double press'), third), 'the picture is another one');
}

async function staysLitAfterAMessage(dark) {
  await dark.expectStaysLit(APP);
  await dark.notify('Hello');
  await dark.expectMessage('a notice', 5);
  await dark.tap(...ONLY_BUTTON);
  await dark.expectApp('the message is gone', APP);
  await dark.expectStaysLit('the message is gone');
}

// The app stays as it was, also for what comes late.
async function hearsNothing(dark, watch, under, covered) {
  for (const press of ['click', 'double', 'long']) await dark.pressButton(press);
  await sleep(PAGE_OPENS_MS);
  await dark.expectApp(`the button under ${under}`, APP);
  checks.check(`${under} is still there`, looksLike(await watch.picture(`${under}, the button`), covered), 'it looks different');
}

async function hearsNothingUnderACover(dark, watch) {
  const openMenu = () => watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
  const battery = (state) => watch.call('POST', '/api/_dev/battery', state);
  const alone = await pictureAlone(watch, 'before the covers');
  const isAsBefore = async (after) => {
    await sleep(BUTTONS_ARE_FREE_AGAIN_MS);
    checks.check(`${after}: the picture is the same`, looksLike(await pictureAlone(watch, after), alone), 'it is another one');
  };

  await openMenu();
  await sleep(PAGE_OPENS_MS);
  const menu = await watch.picture('power menu');
  checks.check('the power menu is over the app', !looksLike(menu, alone), 'it is not');
  await hearsNothing(dark, watch, 'the power menu', menu);
  await dark.backSwipe();
  await isAsBefore('after the power menu');

  await dark.notify('Hello');
  await dark.expectMessage('over the app', 5);
  await sleep(PAGE_OPENS_MS);
  const message = await watch.picture('message');
  await hearsNothing(dark, watch, 'a message', message);
  await openMenu();
  await sleep(PAGE_OPENS_MS);
  checks.check('the power menu opens over a message', looksLike(await watch.picture('menu over message'), menu), 'it does not');
  await dark.backSwipe();
  await sleep(PAGE_OPENS_MS);
  await dark.tap(...ONLY_BUTTON);
  await isAsBefore('after the message');

  const isWarning = async () => (await (await watch.call('GET', '/api/_dev/battery')).json()).shown;
  await battery({ mv: 3200, usb_mv: 0, read_every_ms: 200, countdown_ms: 60000 });
  for (const end = Date.now() + WARNS_WITHIN_MS; !(await isWarning()) && Date.now() < end;) await sleep(100);
  checks.check('the low battery page is over the app', await isWarning(), 'it is not');
  await dark.pressButton('long');
  await dark.pressButton('click');
  await sleep(PAGE_OPENS_MS);
  await dark.expectApp('the button under the low battery page', APP);
  checks.check('the low battery page is still there', await isWarning(), 'it is gone');
  await battery({ mv: 4000, usb_mv: 0 });
  await isAsBefore('after the low battery page');

  await dark.pressButton('click');
  checks.check('the button is for the app again', !looksLike(await pictureAlone(watch, 'pressed again'), alone), 'nothing happens');
}

async function everyWayOut(dark) {
  await dark.backSwipe();
  await dark.expectApp('a swipe to the right', '');
  await dark.expectDark('it is closed');
  await dark.watch.wake();
  await dark.open(APP);
  await dark.pressButton('long');
  await dark.expectApp('a long press of the button', '');
}

async function closesManyTimes(dark, watch) {
  const timers = async () => (await (await watch.call('GET', '/api/_dev/sample')).json()).timers;
  await sleep(NAME_IS_GONE_MS);
  await watch.wake();
  const before = await timers();
  let failed = 0;
  for (let round = 0; round < ROUNDS; round++) {
    await dark.open(APP);
    if (await watch.openApp() !== APP) failed++;
    await dark.closeFromOutside();
    await sleep(300);
    if (await watch.openApp() !== '') failed++;
  }
  const after = await timers();
  checks.check(`opens and closes ${ROUNDS} times`, failed === 0, `${failed} times it did not`);
  checks.check('...and leaves no timer behind', after <= before, `${before} before, ${after} after`);
}

await onWatch(async (dark, watch) => {
  await goesThroughThePictures(dark, watch);
  await staysLitAfterAMessage(dark);
  await hearsNothingUnderACover(dark, watch);
  await everyWayOut(dark);
  await closesManyTimes(dark, watch);
});
checks.exit();
