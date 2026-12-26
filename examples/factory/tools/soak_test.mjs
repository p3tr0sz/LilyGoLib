#!/usr/bin/env node
// Opens and closes apps over and over on the watch and shows which of them do not give their RAM back.
// The watch needs a measuring build (-D LILYGO_DISP_PERF); the simulator works too, but its memory is made up,
// so there it only shows that every app opens and closes.
//
//   node soak_test.mjs --url http://<watch> --pin 123456 [--apps "NFC,BLE Scanner"] [--skip "Mic"]
//                      [--times 20] [--open-ms 2000] [--settle-ms 15000]
//                      [--threshold 1024]
//                      [--result | --stop]
//   --dev-pin      read the PIN from the simulator
//   --settle-ms    how long after a close memory is compared. 15 s suits every app: sound ends its task 10 s after the
//                  last sound, and Wi-Fi rejoins a few seconds after Bluetooth. 5000 is enough for the others.
//                  Stays as set until the watch restarts.
//   --threshold    bytes an app may leave behind at worst
//   --result       show the run started last and start none: for a run that ended while nobody was looking
//   --stop         end the run going on
//
// The run goes on by itself on the watch: Bluetooth apps take Wi-Fi down, so no answer for a while is normal.
// Each round waits for memory to settle; all apps 20 times takes hours. Ctrl-C leaves it running: start the
// script again for the same apps to rejoin it. Once the run has ended, that would start a new one: see --result.
// Exit code 1: an app is over the threshold, the run did not finish, or the build on the watch is too old to judge it;
// 2: the watch did not answer, refused, or has no run to show.
// Not in run_checks.sh: needs a watch or a simulator.
import { follow, lastRun, startOrRejoin, verdict } from './soak_session.mjs';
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
  const settle = args.includes('--settle-ms') ? { settle_ms: Number(option('--settle-ms')) } : {};
  await startOrRejoin(watch, { apps, times: Number(option('--times', 20)), open_ms: Number(option('--open-ms', 2000)), ...settle });
  return report(await follow(watch).catch((error) => {
    throw new Error(`${error.message}\nThe run goes on by itself: --result shows it later.`);
  }));
}

async function main() {
  const watch = new WatchClient(option('--url', 'http://localhost:8080'));
  await watch.get('/api/caps');
  const pin = args.includes('--dev-pin') ? (await watch.get('/api/_dev/pin')).pin : option('--pin');
  if (!pin) throw new Error('pass --pin <pin from the watch> or --dev-pin (simulator)');
  await watch.pair(pin);
  if (args.includes('--result')) return report(await lastRun(watch));
  if (!args.includes('--stop')) return soak(watch);
  await watch.post('/api/_dev/soak', { stop: true });
  return 0;
}

process.exitCode = await main().catch((error) => {
  console.error(error.message);
  return 2;
});
