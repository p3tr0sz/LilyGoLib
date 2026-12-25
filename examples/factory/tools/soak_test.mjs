#!/usr/bin/env node
// Opens and closes apps over and over on the watch and shows which of them do not give their RAM back.
// The watch needs a measuring build (-D LILYGO_DISP_PERF); the simulator works too, but its memory is made up,
// so there it only shows that every app opens and closes.
//
//   node soak_test.mjs --url http://<watch> --pin 123456 [--apps "NFC,BLE Scanner"] [--skip "Mic"]
//                      [--times 20] [--open-ms 2000] [--threshold 1024]
//   --dev-pin      read the PIN from the simulator
//   --threshold    bytes an app may leave behind at worst
//
// The run goes on by itself on the watch: Bluetooth apps take Wi-Fi down, so no answer for a while is normal.
// Each round waits 15 s for memory to settle; all apps 20 times takes hours. Ctrl-C leaves it running;
// start it again with --stop to end it. Exit code 1: an app is over the threshold, or the run got stuck.
import { isBusy, isBusyOrAway, patiently, realClock } from './patient_request.mjs';

const args = process.argv.slice(2);
const option = (name, fallback) => (args.includes(name) ? args[args.indexOf(name) + 1] : fallback);
const BASE = option('--url', 'http://localhost:8080').replace(/\/$/, '');
const TIMES = Number(option('--times', 20));
const OPEN_MS = Number(option('--open-ms', 2000));
const THRESHOLD = Number(option('--threshold', 1024));
const names = (text) => text.split(',').map((name) => name.trim()).filter(Boolean);
const POLL_MS = 3000;
const LOST_AFTER_MS = 10 * 60 * 1000;
let cookie = '';

async function call(method, path, body) {
  const response = await fetch(BASE + path, { method, signal: AbortSignal.timeout(8000),
    headers: { cookie, 'content-type': 'application/json' }, body: body && JSON.stringify(body) });
  const json = await response.json().catch(() => null);
  if (!response.ok) throw Object.assign(new Error(`${method} ${path}: ${response.status} ${json?.message ?? ''}`), { status: response.status });
  return { json, headers: response.headers };
}

async function pair() {
  const pin = args.includes('--dev-pin') ? (await call('GET', '/api/_dev/pin')).json.pin : option('--pin');
  if (!pin) throw new Error('pass --pin <pin from the watch> or --dev-pin (simulator)');
  cookie = (await post('/api/auth/pair', { pin })).headers.get('set-cookie').split(';')[0];
}

const waiting = (mayPass) => ({ mayPass, everyMs: POLL_MS, limitMs: LOST_AFTER_MS });
const read = async (path) => (await patiently(() => call('GET', path), waiting(isBusyOrAway))).json;
// Not sent again when no answer came: the watch may have done it.
const post = (path, body) => patiently(() => call('POST', path, body), waiting(isBusy));

async function run(apps) {
  await post('/api/_dev/soak', { apps, times: TIMES, open_ms: OPEN_MS });
  console.log(`${apps.length} apps, ${TIMES} times each`);
  let shown = '';
  for (;;) {
    await realClock.pause(POLL_MS);
    const soak = await read('/api/_dev/soak');
    if (soak.app !== shown) console.log(`  ${soak.apps_done + 1}/${soak.apps}  ${shown = soak.app}`);
    if (['done', 'stuck', 'stopped', 'idle'].includes(soak.state)) return soak;
  }
}

function show(rows) {
  const line = (cells) => console.log(cells.map((cell, i) => (i ? String(cell).padStart(10) : String(cell).padEnd(18))).join(''));
  line(['app', 'opens', 'counted', 'refused', 'failures', 'last free', 'worst free', 'last blk', 'worst blk']);
  for (const a of rows) {
    line([a.app, a.opens, a.counted, a.refusals, a.failures, a.last_free, a.worst_free, a.last_largest, a.worst_largest]);
  }
}

// idle at the end means the watch restarted: the ledger is gone with it.
function verdict(soak, rows, apps) {
  const over = rows.filter((a) => a.counted && a.worst_free < -THRESHOLD);
  const uncounted = apps.filter((name) => !rows.some((a) => a.app === name && a.counted));
  if (uncounted.length) console.log(`\nnever counted (refused, or interrupted): ${uncounted.join(', ')}`);
  for (const a of over) console.log(`OVER ${THRESHOLD} bytes: ${a.app} left ${-a.worst_free}`);
  if (soak.state !== 'done') console.log(`the run did not finish: ${soak.state === 'idle' ? 'the watch restarted' : soak.state} at ${soak.app}`);
  return over.length || soak.state !== 'done' ? 1 : 0;
}

await read('/api/caps');
await pair();
if (args.includes('--stop')) {
  await post('/api/_dev/soak', { stop: true });
} else {
  const { known } = await read('/api/_dev/soak');
  const skipped = names(option('--skip', ''));
  const apps = (args.includes('--apps') ? names(option('--apps')) : known).filter((name) => !skipped.includes(name));
  const soak = await run(apps);
  const rows = (await read('/api/memory')).apps.filter((a) => apps.includes(a.app));
  show(rows);
  process.exitCode = verdict(soak, rows, apps);
}
