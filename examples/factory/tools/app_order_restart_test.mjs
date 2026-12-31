#!/usr/bin/env node
// The app list keeps its order over a restart, also when the file was saved by firmware that wrote
// hashes of app names, and arranging it keeps the place of an app that is not there. Starts the
// simulator itself, each time on the same card. So do the categories.
//
//   node tools/app_order_restart_test.mjs <simulator binary> <port>
// Not in run_checks.sh: needs a simulator.
import { existsSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port] = process.argv.slice(2);
const SIM = { program, port };
const LIST_IS_BUILT_MS = 12000;                        // later than the web server
const SLIDE_IS_OVER_MS = 1300;

const checks = new Checks();
const card = makeCard();
const ORDER_FILE = join(card, 'sim_flash/config/app_order.json');
const CATEGORY_FILE = join(card, 'sim_flash/config/category_order.json');

// FNV-1a, what that firmware saved of an app's name.
function hashOf(name) {
  let hash = 2166136261;
  for (const byte of Buffer.from(name)) hash = Math.imul(hash ^ byte, 16777619) >>> 0;
  return hash;
}

const savedOrder = () => (existsSync(ORDER_FILE) ? readFileSync(ORDER_FILE, 'utf8') : '(no file)');
const save = (entries) => writeFileSync(ORDER_FILE, `{"order":[${entries.join(',')}]}\n`);
// What firmware from before there was a file left behind.
const saveBeforeFiles = (names) => writeFileSync(join(card, 'watch_app_order.bin'), Buffer.from(Uint32Array.from(names.map(hashOf)).buffer));

// Starts the watch and gives it the time to read its order, or less when that is seen earlier.
const restart = (isOrderRead = () => false) => withWatchOn(card, SIM, async (watch) => {
  for (let waited = 0; waited < LIST_IS_BUILT_MS && !isOrderRead(); waited += 300) await sleep(300);
  watch.mustRun();
});

// Drags WiFi below Bluetooth.
const arrangeCategories = () => withWatchOn(card, SIM, async (watch) => {
  const scroll = (y, y2) => () => watch.swipe(251, y, 251, y2);
  const steps = [() => watch.wake(), scroll(380, 40), ...Array(7).fill(scroll(380, 100)), () => watch.tap(251, 342),
    ...Array(7).fill(scroll(100, 380)), () => watch.swipe(440, 140, 440, 290)];
  for (const step of steps) {
    await step();
    await sleep(SLIDE_IS_OVER_MS);
  }
});

// Opens the Clock category, turns on "Arrange apps" and drags Timer below Alarm, as a finger would.
const arrangeClockApps = () => withWatchOn(card, SIM, async (watch) => {
  const steps = [
    () => watch.wake(),
    () => watch.swipe(251, 380, 251, 40),              // the face -> the categories
    () => watch.swipe(251, 380, 251, 100),
    () => watch.tap(251, 172),                         // Clock
    () => watch.swipe(251, 380, 251, 60),
    () => watch.tap(251, 342),                         // Arrange apps
    () => watch.swipe(440, 138, 440, 300),             // Timer, by its handle
    () => watch.tap(251, 370),                         // Done
  ];
  for (const step of steps) {
    await step();
    await sleep(SLIDE_IS_OVER_MS);
  }
});

try {
  save([hashOf('QRCode'), 12345, hashOf('BLE Scan'), hashOf('Settings')]);
  const converted = '{"order":["qr-code","ble-scan","settings"]}\n';
  await restart(() => savedOrder().includes('"qr-code"'));
  checks.check('an order saved as name hashes becomes ids, unknown ones dropped', savedOrder() === converted, savedOrder());
  await restart();
  checks.check('...and stays the same over the next restart', savedOrder() === converted, savedOrder());

  const damaged = '{"order":["qr-code","ble-';
  writeFileSync(ORDER_FILE, damaged);
  await restart();                                     // throws when the watch does not start or ends
  checks.check('a cut-off file stays as it is, and the watch starts', savedOrder() === damaged, savedOrder());
  saveBeforeFiles(['WiFi', 'NFC']);
  await restart();
  checks.check('...and is not overwritten by an order from before there was a file', savedOrder() === damaged, savedOrder());

  // The simulator has no Clock Tools: that app belongs to boards without the watch UI.
  save(['"stopwatch"', '"clock-tools"', '"timer"', '"alarm"', '"wifi"']);
  await arrangeClockApps();
  checks.check('arranging keeps an app that is not there behind the one it followed',
    savedOrder().startsWith('{"order":["stopwatch","clock-tools","alarm","timer","wifi",'), savedOrder());

  const categories = () => (existsSync(CATEGORY_FILE) ? readFileSync(CATEGORY_FILE, 'utf8') : '(no file)');
  checks.check('categories that nobody arranged have no file', categories() === '(no file)', categories());
  await arrangeCategories();
  checks.check('...and are saved once they are arranged', categories().startsWith('{"order":["Bluetooth","WiFi","RF"'), categories());
  const arranged = categories();
  await restart();
  checks.check('...and stay so over a restart', categories() === arranged, categories());
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
