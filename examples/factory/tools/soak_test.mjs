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
// Each round waits 15 s for memory to settle; all apps 20 times takes hours. Ctrl-C leaves it running: start the
// script again for the same apps to rejoin it, or with --stop to end it.
// Exit code 1: an app is over the threshold, or the run did not finish; 2: the watch did not answer or refused.
import { follow, startOrRejoin, verdict } from './soak_session.mjs';
import { WatchClient } from './watch_client.mjs';

const args = process.argv.slice(2);
const option = (name, fallback) => (args.includes(name) ? args[args.indexOf(name) + 1] : fallback);
const names = (text) => text.split(',').map((name) => name.trim()).filter(Boolean);

function show(rows) {
  const line = (cells) => console.log(cells.map((cell, i) => (i ? String(cell).padStart(11) : String(cell).padEnd(18))).join(''));
  line(['app', 'opens', 'counted', 'refused', 'failures', 'last free', 'worst free', 'last blk', 'worst blk']);
  for (const a of rows.toSorted((x, y) => x.worst_free - y.worst_free)) {
    line([a.app, a.opens, a.counted, a.refusals, a.failures, a.last_free, a.worst_free, a.last_largest, a.worst_largest]);
  }
}

// Prints what the run showed; returns the exit code.
function report(soak) {
  show(soak.results ?? []);
  const { lines, good } = verdict(soak, Number(option('--threshold', 1024)));
  if (lines.length) console.log(`\n${lines.join('\n')}`);
  return good ? 0 : 1;
}

async function soak(watch) {
  const { known } = await watch.get('/api/_dev/soak');
  const skipped = names(option('--skip', ''));
  const apps = (args.includes('--apps') ? names(option('--apps')) : known).filter((name) => !skipped.includes(name));
  await startOrRejoin(watch, { apps, times: Number(option('--times', 20)), open_ms: Number(option('--open-ms', 2000)) });
  return report(await follow(watch));
}

async function main() {
  const watch = new WatchClient(option('--url', 'http://localhost:8080'));
  await watch.get('/api/caps');
  const pin = args.includes('--dev-pin') ? (await watch.get('/api/_dev/pin')).pin : option('--pin');
  if (!pin) throw new Error('pass --pin <pin from the watch> or --dev-pin (simulator)');
  await watch.pair(pin);
  if (!args.includes('--stop')) return soak(watch);
  await watch.post('/api/_dev/soak', { stop: true });
  return 0;
}

process.exitCode = await main().catch((error) => {
  console.error(error.message);
  return 2;
});
