#!/usr/bin/env node
// The desktop's scan when the watch has no memory for the result: GET answers 503 busy, no event is sent, and the
// result is there once memory is. macOS only (tools/simulator_faults.mjs).
// Not in run_checks.sh: needs a simulator.
//
//   node apps/ble-scanner/tests/ble_scan_no_memory_test.mjs <simulator binary> <port>
import { Checks, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port] = process.argv.slice(2);
const REPORT_ROOM = 64 * 1024;                         // as in web/ble_scan_routes.cpp
const SCAN_S = 1, SCAN_IS_OVER_MS = 2500;

const checks = new Checks();

// {status, result} or {status, error}, also of an answer that is an error.
const ask = (watch, method, body) => watch.call(method, '/api/ble/scan', body)
  .then(async (answer) => ({ status: answer.status, result: await answer.json() }),
    (error) => ({ status: error.status, error: error.message }));

const hasDevices = ({ status, result }) => status === 200 && !result.scanning && result.devices.length > 0;

async function scan(watch, events) {
  const before = events.length;
  const { status } = await ask(watch, 'POST', { seconds: SCAN_S });
  await sleep(SCAN_IS_OVER_MS);
  return { status, told: events.slice(before).filter(({ t }) => t === 'ble.scan') };
}

async function scansWithoutMemory(watch, faults, events) {
  faults.refuseBlocksOf(REPORT_ROOM);
  const { status, told } = await scan(watch, events);
  checks.check('a scan starts without memory for its result', status === 202, status);
  checks.check('...and sends no event', told.length === 0, JSON.stringify(told));
  const answer = await ask(watch, 'GET');
  checks.check('GET answers 503 busy', answer.status === 503 && /"busy"/.test(answer.error), JSON.stringify(answer));
  faults.refuseNothing();
  const kept = await ask(watch, 'GET');
  checks.check('the result is there once memory is', hasDevices(kept), JSON.stringify(kept));
}

async function scansWithMemory(watch, events) {
  const { status, told } = await scan(watch, events);
  checks.check('the next scan starts', status === 202, status);
  checks.check('...and sends its result', told.length === 1 && told[0].d.devices.length > 0, JSON.stringify(told));
}

const faults = new SimulatorFaults();
try {
  await withFreshWatch({ program, port }, async (watch) => {
    const events = await watch.hearEvents();
    await scansWithoutMemory(watch, faults, events);
    await scansWithMemory(watch, events);
    watch.mustRun();
  });
} finally {
  faults.end();
}
checks.exit();
