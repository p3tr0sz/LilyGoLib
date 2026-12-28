#!/usr/bin/env node
// However a person ends the watch, the steps since the last saving are in the file: fewer than 10 are not worth a write until
// then. The simulator does not end, so the file is read while it stands on its last screen. Takes about two minutes.
//
//   node tools/steps_saved_at_the_end_test.mjs <simulator binary> <port>
// Not in run_checks.sh: needs a simulator.
import { existsSync, readFileSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port] = process.argv.slice(2);
const STANDS_MS = 6000, OPENS_MS = 1500, ENDS_MS = 3000;
const WALKED_BEFORE = 20, FEW = 5;

const openPower = (watch) => watch.launch('Power');
const openMenu = (watch) => watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
const nothing = async () => {};
const holdAt = (x, y) => (watch) => watch.hold(x, y);

async function installFirmware(watch) {
  const image = Buffer.alloc(4096, 0xA5);
  image[0] = 0xE9;
  const upload = await fetch(`${watch.base}/api/ota/upload`, { method: 'POST', headers: { cookie: watch.cookie() }, body: image });
  if (!upload.ok) throw new Error(`upload: ${upload.status}`);
  await watch.call('POST', '/api/ota/commit', {});
}

const WAYS = [
  { name: 'Power, Power off', open: openPower, act: holdAt(200, 110) },
  { name: 'Power, Sleep', open: openPower, act: (watch) => watch.tap(200, 210) },
  { name: 'Power, Restart', open: openPower, act: holdAt(200, 310) },
  { name: 'Power menu, Power off', open: openMenu, act: holdAt(250, 121) },
  { name: 'Power menu, Restart', open: openMenu, act: holdAt(250, 209) },
  { name: 'Power menu, Sleep', open: openMenu, act: (watch) => watch.tap(250, 297) },
  { name: 'Restart from the desktop', open: nothing, act: (watch) => watch.call('POST', '/api/system/reboot', {}) },
  { name: 'New firmware from the desktop', open: nothing, act: installFirmware },
];

const checks = new Checks();
for (const { name, open, act } of WAYS) {
  const card = makeCard();
  const file = join(card, 'sim_flash/config/steps.json');
  const saved = () => (existsSync(file) ? readFileSync(file, 'utf8') : '');
  const inFile = () => JSON.parse(saved() || '{}').steps;
  try {
    await withWatchOn(card, { program, port, environment: { TZ: 'UTC' } }, async (watch) => {
      await sleep(STANDS_MS);
      await watch.call('POST', '/api/time', { epoch: Math.floor(Date.now() / 1000), offset_min: 0 });
      await watch.call('POST', '/api/_dev/parts', { walk_steps: WALKED_BEFORE });
      await sleep(OPENS_MS);                           // the first count of a day is written at once
      await watch.call('POST', '/api/_dev/parts', { walk_steps: FEW });
      await open(watch);
      await sleep(OPENS_MS);
      checks.check(`${name}: not saved before`, inFile() < WALKED_BEFORE + FEW, saved() || 'no file');
      await act(watch);
      await sleep(ENDS_MS);
      checks.check(`${name}: saved`, inFile() === WALKED_BEFORE + FEW, saved() || 'no file');
      watch.mustRun();
    });
  } finally {
    rmSync(card, { recursive: true, force: true });
  }
}
checks.exit();
