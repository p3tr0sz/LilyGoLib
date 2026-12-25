// Unit tests of web_api_test_memory.mjs: on a watch that does something wrong, a check fails and the rest still
// runs. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { testSoak } from './web_api_test_memory.mjs';

// A watch whose soak run says it is done, although it opened nothing.
function lazyWatch() {
  let run = null;
  const known = ['Timer', 'Alarm'];
  const status = () => ({ state: 'idle', app: '', apps_done: 0, not_opened: 0, known, ...run });
  const start = ({ apps, times, open_ms, stop }) => {
    if (stop) { run.state = 'stopped'; return 200; }
    if (!Array.isArray(apps) || !apps.length || !times || open_ms === undefined || typeof apps[0] !== 'string') return 400;
    if (!apps.every((app) => known.includes(app))) return 404;
    if (run?.state === 'waiting') return 409;
    run = { state: 'waiting', plan: apps, times, app: apps[0], apps_done: 0, not_opened: 0 };
    return 200;
  };
  return async (method, path, body) => {
    if (method === 'POST') return { status: start(body), json: status() };
    const json = status();
    if (run?.state === 'waiting') run = { ...run, state: run.times > 2 ? 'holding' : 'done', apps_done: run.plan.length };
    return { status: 200, json };
  };
}

test('a run that opened nothing is one failed check with a reason, and the checks after it are made', async () => {
  const checks = [];
  const until = async (read, wanted) => {
    for (let i = 0; i < 5; i++) { const value = await read(); if (wanted(value)) return value; }
    return read();
  };
  await testSoak({ call: lazyWatch(), check: (name, ok, detail) => checks.push({ name, ok, detail }), until, row: async () => undefined });
  assert.deepEqual(checks.filter(({ ok }) => !ok), [
    { name: 'soak rounds are counted in the ledger', ok: false, detail: 'no row for Timer: the run never opened it' }]);
  assert.equal(checks.at(-1).name, 'soak stops halfway and closes the app');
});
