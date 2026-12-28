#!/usr/bin/env node
// Takes a screenshot of every app the simulator can open, top to bottom, and compares two sets.
// The screens must not change while their code is rewritten; any difference is a bug or is listed
// in docs/next-step-sd-apps-and-memory.md.
//
//   tools/run_still_sim.sh <binary> 8191 &
//   node app_screenshots.mjs take --url http://localhost:8191 --out <dir> [--app "QR Code"]
//   node app_screenshots.mjs compare <before dir> <after dir>
//
// Sub-pages: app_screens/<app>.json lists steps ({tap:[x,y]} {long:[x,y]} {swipe:[x,y,x2,y2]}
// {wait:ms} {shot:"name"}), run after the app is opened again.
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { decodePng, encodePng } from './png_rgb.mjs';
import { addressFrom } from './watch_address.mjs';

const HERE = dirname(fileURLToPath(import.meta.url));
const APPS = ['Airspace', 'Alarm', 'Authenticator', 'Automation', 'BLE HID', 'BLE Scanner', 'Beacon Spam',
  'Compass', 'Deauth Flood', 'Display Test', 'Evil Portal', 'FIDO2 Key', 'Files', 'GNSS', 'Help', 'I2C Scanner',
  'INA219', 'IR Player', 'IR Recorder', 'IR Send', 'Keyboard', 'LoRa Hub', 'LoRaWAN', 'Monitor', 'Music Eyes',
  'NFC', 'NFC Card', 'NRF24', 'Net Radio', 'Player', 'Power', 'Presence', 'QR Code', 'Recorder', 'SD Card', 'Scripts',
  'Sensor', 'Sentinel', 'Settings', 'Steps', 'Stopwatch', 'Sub-G', 'Terminal', 'Thermal', 'Timer', 'Track Log', 'Vibration',
  'WiFi', 'WiFi Analyzer', 'WiFi Sniffer', 'WiFi Tools', 'Wardrive',
  // Last: without a microphone (the simulator) its error screen has no way back.
  'Mic'];
// Never the same twice: only that the screen exists is checked.
const ANIMATED = ['music-eyes'];
const MAX_SCROLLS = 12;
const SETTLE_MS = 1500;
const TITLE_ROWS = 57, SCROLLBAR_COLUMN = 488, MAX_SHIFT = 60;
const args = process.argv.slice(2);
const option = (name, fallback) => (args.includes(name) ? args[args.indexOf(name) + 1] : fallback);
const pause = (ms) => new Promise((done) => setTimeout(done, ms));
const slug = (name) => name.toLowerCase().replace(/[^a-z0-9]+/g, '-');

function connect(base) {
  let cookie = '';
  const call = (method, path, body) => fetch(base + path, {
    method, headers: { cookie, 'content-type': 'application/json' }, body: body && JSON.stringify(body) });
  return {
    async pair() {
      for (let attempt = 0; attempt < 60; attempt++) {
        if (await call('GET', '/api/caps').then((r) => r.ok, () => false)) break;
        await pause(500);
      }
      const { pin } = await (await call('GET', '/api/_dev/pin')).json();
      cookie = (await call('POST', '/api/auth/pair', { pin })).headers.get('set-cookie').split(';')[0];
    },
    input: (body) => call('POST', '/api/input', body),
    openApp: async () => (await (await call('GET', '/api/_dev/resources')).json()).app,
    launch: async (name) => (await call('POST', '/api/_dev/launch', { name })).status === 200,
    async screen() {
      const r = await call('GET', '/api/screen?format=rgb565');
      const pixels = Buffer.from(await r.arrayBuffer());
      return { width: +r.headers.get('x-width'), height: +r.headers.get('x-height'), pixels };
    },
  };
}

async function close(watch) {
  for (let attempt = 0; attempt < 8 && (await watch.openApp()); attempt++) {
    const y = attempt % 2 ? 25 : 220;                 // the title bar, when a keyboard fills the page
    await watch.input({ type: 'swipe', x: 40, y, x2: 470, y2: y });
    await pause(900);
  }
  return !(await watch.openApp());
}

async function open(watch, name) {
  await watch.input({ type: 'button', name: 'wake' });
  if (!(await watch.launch(name)) || !(await watch.openApp())) return false;
  await pause(SETTLE_MS);
  return true;
}

const save = (dir, name, shot) => writeFileSync(join(dir, `${name}.png`), encodePng(shot));

async function shootScrolling(watch, dir, name) {
  let last = await watch.screen();
  save(dir, `${slug(name)}-0`, last);
  for (let page = 1; page <= MAX_SCROLLS; page++) {
    await watch.input({ type: 'swipe', x: 490, y: 330, x2: 490, y2: 130 });
    await pause(SETTLE_MS);
    if (!(await watch.openApp())) break;
    const next = await watch.screen();
    if (next.pixels.equals(last.pixels)) break;
    save(dir, `${slug(name)}-${page}`, next);
    last = next;
  }
}

async function runSteps(watch, dir, name, steps) {
  for (const step of steps) {
    if (step.tap) await watch.input({ type: 'tap', x: step.tap[0], y: step.tap[1] });
    if (step.long) await watch.input({ type: 'long', x: step.long[0], y: step.long[1] });
    if (step.swipe) await watch.input({ type: 'swipe', x: step.swipe[0], y: step.swipe[1], x2: step.swipe[2], y2: step.swipe[3] });
    await pause(step.wait ?? (step.shot ? 0 : SETTLE_MS));
    if (step.shot) save(dir, `${slug(name)}-${step.shot}`, await watch.screen());
  }
}

async function take(dir) {
  const watch = connect(addressFrom(process.argv));
  mkdirSync(dir, { recursive: true });
  await watch.pair();
  const only = option('--app');
  for (const name of only ? [only] : APPS) {
    if (!(await open(watch, name))) { console.log(`  --    ${name}: not in this build`); continue; }
    await shootScrolling(watch, dir, name);
    if (!(await close(watch))) { console.log(`  STUCK ${name}: did not close, stopping here`); return; }
    const flow = join(HERE, 'app_screens', `${slug(name)}.json`);
    if (existsSync(flow)) {
      await open(watch, name);
      await runSteps(watch, dir, name, JSON.parse(readFileSync(flow, 'utf8')));
      if (!(await close(watch))) { console.log(`  STUCK ${name}: did not close after its steps`); return; }
    }
    console.log(`  shot  ${name}`);
  }
}

// Rows y of `before` and y + shift of `after`, over the columns left of the scrollbar.
function differingPixels(before, after, fromRow, toRow, columns, shift) {
  let differing = 0;
  for (let y = fromRow; y < toRow; y++) {
    if (y + shift < fromRow || y + shift >= before.height) continue;
    const a = y * before.width * 3, b = (y + shift) * before.width * 3, length = columns * 3;
    if (before.rgb.compare(after.rgb, b, b + length, a, a + length) === 0) continue;
    for (let x = 0; x < length; x += 3) {
      if (before.rgb.compare(after.rgb, b + x, b + x + 3, a + x, a + x + 3) !== 0) differing++;
    }
  }
  return differing;
}

// A list keeps sliding after a swipe and stops a few pixels apart from run to run, so a page may
// be shifted as a whole; its title bar may not.
function countDifferences(before, after) {
  if (before.width !== after.width || before.height !== after.height) return Infinity;
  const whole = differingPixels(before, after, 0, before.height, before.width, 0);
  if (!whole) return 0;
  const title = differingPixels(before, after, 0, TITLE_ROWS, before.width, 0);
  let least = whole;
  for (let shift = -MAX_SHIFT; shift <= MAX_SHIFT && least; shift++) {
    least = Math.min(least, title + differingPixels(before, after, TITLE_ROWS, before.height, SCROLLBAR_COLUMN, shift));
  }
  return least;
}

function compare(beforeDir, afterDir) {
  const shots = (dir) => readdirSync(dir).filter((f) => f.endsWith('.png'));
  let failed = 0;
  for (const file of [...new Set([...shots(beforeDir), ...shots(afterDir)])].sort()) {
    const paths = [join(beforeDir, file), join(afterDir, file)];
    const missing = paths.find((p) => !existsSync(p));
    if (!missing && ANIMATED.some((app) => file.startsWith(app))) continue;
    const differing = missing ? 0 : countDifferences(...paths.map((p) => decodePng(readFileSync(p))));
    if (!missing && !differing) continue;
    failed++;
    console.log(missing ? `  MISSING ${missing}` : `  DIFF  ${file}: ${differing} pixels`);
  }
  console.log(failed ? `${failed} screens differ` : 'all screens equal');
  return failed ? 1 : 0;
}

if (args[0] === 'take') await take(option('--out', 'screens'));
else if (args[0] === 'compare') process.exitCode = compare(args[1], args[2]);
else { console.log('app_screenshots.mjs take|compare'); process.exitCode = 2; }
