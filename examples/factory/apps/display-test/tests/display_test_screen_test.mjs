#!/usr/bin/env node
// The app in the shell, on the simulator of the watch: finger and button, a message over it that must not take the light
// away, every way out, and that nothing is left after many rounds.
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
  await everyWayOut(dark);
  await closesManyTimes(dark, watch);
});
checks.exit();
