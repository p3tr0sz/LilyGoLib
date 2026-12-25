#!/usr/bin/env node
// The app list keeps its order over a restart, also when the file was saved by firmware that wrote
// hashes of app names, and arranging it keeps the place of an app that is not there. Starts the
// simulator itself, each time on the same fresh card.
//
//   node tools/app_order_restart_test.mjs <simulator binary> <port>
import { execFileSync, spawn } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync, existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const PROGRAM = resolve(process.argv[2]);
const PORT = process.argv[3];
const URL_BASE = `http://localhost:${PORT}`;
const TOOLS = dirname(fileURLToPath(import.meta.url));
const card = mkdtempSync(join(tmpdir(), 'app_order.'));
const ORDER_FILE = join(card, 'sim_flash/config/app_order.json');
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
let failed = 0;

function check(name, ok, detail) {
  console.log(`  ${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : `\n       ${detail}`}`);
  if (!ok) failed++;
}

// FNV-1a, what that firmware saved of an app's name.
function hashOf(name) {
  let hash = 2166136261;
  for (const byte of Buffer.from(name)) hash = Math.imul(hash ^ byte, 16777619) >>> 0;
  return hash;
}

async function whileRunning(work, isListBuilt) {
  const sim = spawn(PROGRAM, [], { cwd: card, env: { ...process.env, TWATCH_SIM_WEB_PORT: PORT }, stdio: 'ignore' });
  const ended = new Promise((done) => sim.once('exit', done));
  try {
    const answers = () => fetch(`${URL_BASE}/api/_dev/pin`).then((r) => r.ok, () => false);
    for (let i = 0; i < 100 && !(await answers()); i++) await sleep(300);
    for (let i = 0; i < 40 && !isListBuilt(); i++) await sleep(300);        // later than the server
    return await work();
  } finally {
    sim.kill();
    await ended;
  }
}

const savedOrder = () => (existsSync(ORDER_FILE) ? readFileSync(ORDER_FILE, 'utf8') : '(no file)');
// What firmware from before there was a file left behind.
const saveBeforeFiles = (names) => writeFileSync(join(card, 'watch_app_order.bin'), Buffer.from(Uint32Array.from(names.map(hashOf)).buffer));

// Opens the Clock category, turns on "Arrange apps" and drags Timer below Alarm, as a finger would.
async function arrangeClockApps() {
  let cookie = '';
  const post = (path, body) => fetch(URL_BASE + path, { method: 'POST', headers: { cookie, 'content-type': 'application/json' }, body: JSON.stringify(body) });
  const { pin } = await (await fetch(`${URL_BASE}/api/_dev/pin`)).json();
  cookie = (await post('/api/auth/pair', { pin })).headers.get('set-cookie').split(';')[0];
  const steps = [
    { type: 'button', name: 'wake' },
    { type: 'swipe', x: 251, y: 380, x2: 251, y2: 40 },          // the face -> the categories
    { type: 'swipe', x: 251, y: 330, x2: 251, y2: 100 }, { type: 'swipe', x: 251, y: 330, x2: 251, y2: 100 },
    { type: 'tap', x: 251, y: 135 },                             // Clock
    { type: 'swipe', x: 251, y: 330, x2: 251, y2: 60 },
    { type: 'tap', x: 251, y: 342 },                             // Arrange apps
    { type: 'swipe', x: 440, y: 148, x2: 440, y2: 310 },         // Timer, by its handle
    { type: 'tap', x: 251, y: 342 },                             // Done
  ];
  for (const step of steps) {
    await post('/api/input', step);
    await sleep(1300);
  }
}

const save = (entries) => writeFileSync(ORDER_FILE, `{"order":[${entries.join(',')}]}\n`);

try {
  execFileSync(join(TOOLS, 'make_test_card.sh'), [card]);
  save([hashOf('QRCode'), 12345, hashOf('BLE Scan'), hashOf('Settings')]);
  const converted = '{"order":["qr-code","ble-scan","settings"]}\n';
  await whileRunning(async () => {}, () => savedOrder().includes('"qr-code"'));
  check('an order saved as name hashes becomes ids, unknown ones dropped', savedOrder() === converted, savedOrder());
  await whileRunning(async () => {}, () => false);              // nothing to wait for: the full time
  check('...and stays the same over the next restart', savedOrder() === converted, savedOrder());
  const damaged = '{"order":["qr-code","ble-';
  writeFileSync(ORDER_FILE, damaged);
  const runs = await whileRunning(async () => (await fetch(`${URL_BASE}/api/_dev/pin`)).ok, () => false);
  check('a cut-off file does not keep the watch from starting', runs && savedOrder() === damaged, savedOrder());
  saveBeforeFiles(['WiFi', 'NFC']);
  await whileRunning(async () => {}, () => false);
  check('...and is not overwritten by an order from before there was a file', savedOrder() === damaged, savedOrder());
  // The simulator has no Clock Tools: that app belongs to boards without the watch UI.
  save(['"stopwatch"', '"clock-tools"', '"timer"', '"alarm"', '"wifi"']);
  await whileRunning(arrangeClockApps, () => true);
  check('arranging keeps an app that is not there behind the one it followed',
    savedOrder().startsWith('{"order":["stopwatch","clock-tools","alarm","timer","wifi",'), savedOrder());
} finally {
  rmSync(card, { recursive: true, force: true });
}
console.log(failed ? `${failed} failed` : 'all ok');
process.exit(failed ? 1 : 0);
