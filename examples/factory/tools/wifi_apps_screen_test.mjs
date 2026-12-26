#!/usr/bin/env node
// WiFi and WiFi Analyzer list the networks their own scan finds, also when they were opened during a scan of the web
// desktop. The simulated radio finds the same ones each time, or none when the test says so.
// Not in run_checks.sh: needs a simulator.
//
//   node tools/wifi_apps_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
import { Checks, looksLike, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SETTLED_MS = 1500;                                // the app has slid in, or its scan has ended
const SCAN_NETWORKS = [250, 316];                       // the button of WiFi, with the page scrolled to its end
const checks = new Checks();

const SCANS = {
  async 'WiFi'(watch) {
    await watch.swipe(490, 380, 490, 80);
    await sleep(SETTLED_MS);
    await watch.tap(...SCAN_NETWORKS);
    await sleep(SETTLED_MS);
  },
  async 'WiFi Analyzer'() {},                           // as soon as it opens
};

async function pictureOf(watch, name, when) {
  await watch.launch(name);
  await sleep(SETTLED_MS);
  await SCANS[name](watch);
  checks.check(`${name} is open ${when}`, await watch.openApp() === name, await watch.openApp());
  const picture = await watch.picture(`${name} ${when}`);
  await watch.swipe(40, 220, 470, 220);
  await sleep(SETTLED_MS);
  return picture;
}

async function listsItsNetworks(watch, name) {
  await watch.call('POST', '/api/_dev/refuse', { resource: 'Wi-Fi networks' });
  const empty = await pictureOf(watch, name, 'with no network around');
  const usual = await pictureOf(watch, name, 'as usual');
  await watch.call('POST', '/api/wifi/scan', {});
  const during = await pictureOf(watch, name, 'during a scan of the desktop');
  checks.check(`${name} lists networks`, !looksLike(usual, empty), 'it looks as with no network around');
  checks.check('...the same ones when it was opened during a scan of the desktop', looksLike(during, usual), 'it looks different');
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  await sleep(SETTLED_MS);
  await watch.wake();
  await sleep(SETTLED_MS);
  for (const name of Object.keys(SCANS)) await listsItsNetworks(watch, name);
}).catch((error) => checks.check('both apps were tried', false, error.message));
checks.exit();
