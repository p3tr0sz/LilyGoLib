#!/usr/bin/env node
// One press of a button of the board puts the display to sleep, from the face, the list and an app, and
// the next one lights it again.
//
//   node tools/button_sleep_test.mjs <simulator binary> <port>
// Not in run_checks.sh: needs a simulator.
import { Checks, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port] = process.argv.slice(2);
const SETTLED_MS = 1500;                               // also longer than a press after the light is ignored
const checks = new Checks();

await withFreshWatch({ program, port }, async (watch) => {
  const press = async () => {
    await watch.call('POST', '/api/_dev/button', { press: 'click' });
    await sleep(SETTLED_MS);
    return (await (await watch.call('GET', '/api/_dev/display')).json()).dark;
  };
  const PLACES = {
    'the face': async () => {},
    'the list of the apps': () => watch.swipe(251, 380, 251, 40),
    'an app': () => watch.launch('Timer'),
  };
  for (const [place, go] of Object.entries(PLACES)) {
    await watch.wake();
    await sleep(SETTLED_MS);
    await go();
    await sleep(SETTLED_MS);
    checks.check(`a press on ${place} makes it dark`, await press(), 'it is lit');
    checks.check('...and the next one lights it', !await press(), 'it is dark');
    if (place === 'an app') checks.check('...and the app is still open', await watch.openApp() === 'Timer', await watch.openApp());
  }
});
checks.exit();
