// The memory part of web_api_test.mjs: failed allocations, what an app leaves behind, the low-memory notice, and
// the soak run. The simulator's memory is set through /api/_dev/memory; opening apps needs /api/_dev/launch,
// which the mock does not have.
export const DEFAULT_RAM = { free: 40960, largest: 20480 };
const SETTLE_MS = 300;
const LEAKED = 'Stopwatch';          // loses 1 KB in testLeak(), so that is its worst change from then on

export async function testMemory({ call, check, dev }) {
  console.log('memory');
  const memory = async () => ({ failures: [], apps: [], ...(await call('GET', '/api/memory')).json });
  const set = (body) => call('POST', '/api/_dev/memory', body);
  const until = async (read, wanted, ms = 6000) => {
    const end = Date.now() + ms;
    for (;;) {
      const value = await read();
      if (wanted(value) || Date.now() > end) return value;
      await new Promise((done) => setTimeout(done, 100));
    }
  };
  const row = async (app) => (await memory()).apps.find((a) => a.app === app);

  await testReport(call, check);
  if (!dev) return;
  await testBadHooks(set, check);
  await testFractions(set, memory, check);

  await set({ fail: { size: 4321, caps: 2052 } });
  const failed = (m) => m.failures.some((f) => f.size === 4321);
  const { failures } = await until(memory, failed);
  const failure = failures.find((f) => f.size === 4321);
  check('memory: a failed allocation shows size, caps, function, task and time', failure?.caps === 2052 &&
    failure.function && failure.task === 'sim-task' && Number.isInteger(failure.uptime_ms) && failure.app === '', failure);

  if ((await call('GET', '/api/_dev/resources')).status !== 200) {
    console.log('  apps and memory: /api/_dev/launch absent (mock) — skipped');
    return;
  }
  const watch = { call, check, memory, set, until, row };
  await set({ settle_ms: SETTLE_MS });
  await testLeak(watch);
  await testLowMemory(watch);
  await testSoak(watch);
  await set({ ...DEFAULT_RAM, settle_ms: 15000 });
}

async function testReport(call, check) {
  const r = await call('GET', '/api/memory');
  const m = r.json;
  check('GET /api/memory', r.status === 200 && Number.isInteger(m?.free) && m.largest <= m.free &&
    Array.isArray(m.failures) && Number.isInteger(m.dropped) && Array.isArray(m.apps), m);
  const { every_s, at_s = [], free_kb, largest_kb } = m?.history ?? {};
  check('memory history: each sample has a time and both figures, at most a day of them', every_s === 60 && at_s.length > 0 &&
    at_s.length <= 1440 && free_kb?.length === at_s.length && largest_kb?.length === at_s.length, m?.history);
  check('memory history: the times go up to now', at_s.every((at, i) => Number.isInteger(at) && (i === 0 || at >= at_s[i - 1] + 59)) &&
    Number.isInteger(m?.uptime_s) && at_s.at(-1) <= m.uptime_s, { uptime_s: m?.uptime_s, at_s });
  check('memory: POST is not a route', (await call('POST', '/api/memory', {})).status === 404);
}

async function testBadHooks(set, check) {
  const bad = [{}, { free: 1000 }, { largest: 1000 }, { free: 1000, largest: 2000 }, { free: -1, largest: 0 },
    { free: 'x', largest: 1 }, { fail: {} }, { fail: { size: 10 } }, { fail: { size: -1, caps: 0 } }, { fail: 7 },
    { settle_ms: 'soon' }, { settle_ms: 1e12 }, { psram: -1 }, { psram: 'x' }, { psram_largest: 1000 },
    { psram: 1000, psram_largest: 2000 }, { psram: 1000, psram_largest: 'x' }, { psram: 1000, psram_largest: -1 },
    { free: 4294967295.5, largest: 0 }, { psram: 1000, psram_largest: null }, { fail: null }, 7, 'psram', true, null, [], [7]];
  const answers = [];
  for (const body of bad) answers.push((await set(body)).status);
  check('memory hook: missing or bad fields 400', answers.every((status) => status === 400), answers);
}

// Both figures round to the same number, so the second is not the larger one.
async function testFractions(set, memory, check) {
  const { status } = await set({ free: 60000.2, largest: 60000.8 });
  const { free, largest } = await memory();
  check('memory hook: fractions are rounded down', status === 200 && free === 60000 && largest === 60000, { status, free, largest });
  await set(DEFAULT_RAM);
}

async function closeApp({ call, until }) {
  const openApp = async () => (await call('GET', '/api/_dev/resources')).json.app;
  for (let attempt = 0; attempt < 5 && (await openApp()); attempt++) {
    await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
    await until(openApp, (app) => app === '', 1500);
  }
}

async function testLeak(watch) {
  const { call, check, set, until, row, memory } = watch;
  await closeApp(watch);
  await set({ free: 60000, largest: 40000 });
  await new Promise((done) => setTimeout(done, 2 * SETTLE_MS));     // at rest: the next open is counted
  await call('POST', '/api/_dev/launch', { name: LEAKED });
  await set({ fail: { size: 777, caps: 4 } });
  const inApp = (await until(memory, (m) => m.failures.some((f) => f.size === 777))).failures.find((f) => f.size === 777);
  check('memory: a failure in an app carries its name and the RAM left', inApp?.app === LEAKED && inApp.free === 60000, inApp);
  await set({ free: 60000 - 1024, largest: 40000 });
  await closeApp(watch);
  const leak = await until(() => row(LEAKED), (a) => a?.counted > 0);
  check('memory: a leak of 1 KB shows in the ledger', leak?.counted === 1 && leak.last_free === -1024 &&
    leak.worst_free === -1024 && leak.last_largest === 0 && leak.failures === 1, leak);
  check('memory: the app that lost most comes first', (await memory()).apps[0]?.app === LEAKED);
}

export const messageOpen = async ({ call }) => (await call('GET', '/api/_dev/resources')).json?.message_open === true;

// A tap anywhere closes it.
export async function closeMessage(watch) {
  for (let attempt = 0; attempt < 5 && (await messageOpen(watch)); attempt++) {
    await watch.call('POST', '/api/input', { type: 'tap', x: 205, y: 250 });
    await watch.until(() => messageOpen(watch), (open) => !open, 1500);
  }
}

async function testLowMemory(watch) {
  const { call, check, set, until } = watch;
  const told = async () => ((await call('GET', '/api/notify')).json?.items ?? []).filter((n) => n.title === 'Memory is low').length;
  const twoChecks = () => new Promise((done) => setTimeout(done, 4500));          // it looks every 2 s
  await closeMessage(watch);
  await set({ free: 60000, largest: 40000 });
  await twoChecks();
  const before = await told();
  await call('POST', '/api/notify', { title: 'In the way', vibrate: false });
  await set({ free: 60000, largest: 12000 });
  await twoChecks();
  check('memory: low memory waits while another message is open', (await told()) === before, { before, now: await told() });
  await closeMessage(watch);
  const shown = await until(() => messageOpen(watch), (open) => open);
  check('memory: low memory is told when that one is closed', shown && (await told()) === before + 1,
    { shown, before, now: await told() });
  const { json: display } = await call('GET', '/api/_dev/display');
  check('memory: that message does not keep the display lit, as nobody may be there', display?.may_go_dark === true, display);
  await closeMessage(watch);
  await twoChecks();
  check('memory: low memory is told once', !(await messageOpen(watch)) && (await told()) === before + 1,
    { open: await messageOpen(watch), before, now: await told() });
  await set({ free: 60000, largest: 40000 });
}

export async function testSoak({ call, check, until }) {
  const soak = async (body) => (await call('POST', '/api/_dev/soak', body)).status;
  const statuses = [await soak({}), await soak({ apps: [], times: 1, open_ms: 0 }), await soak({ apps: 'Timer', times: 1, open_ms: 0 }),
    await soak({ apps: ['Timer'], times: 0, open_ms: 0 }), await soak({ apps: ['Timer'], times: 1 }),
    await soak({ apps: [5], times: 1, open_ms: 0 })];
  for (const settle_ms of [-1, 60001, 'soon', null]) statuses.push(await soak({ apps: ['Timer'], times: 1, open_ms: 0, settle_ms }));
  statuses.push((await call('POST', '/api/_dev/soak', '{"apps":["Timer"],"times":-nan,"open_ms":0}', { raw: true })).status);
  check('soak: missing or bad fields 400', statuses.every((status) => status === 400), statuses);
  check('soak: unknown app 404', (await soak({ apps: ['No "such" app'], times: 1, open_ms: 0, settle_ms: 60000 })) === 404);

  const state = async () => (await call('GET', '/api/_dev/soak')).json ?? {};
  check('soak starts', (await soak({ apps: ['Timer', LEAKED], times: 2, open_ms: 300 })) === 200);
  check('soak: a second start is refused', (await soak({ apps: ['Timer'], times: 1, open_ms: 0 })) === 409);
  const { plan, times, settle_ms: usual } = await state();
  check('soak: which run is going on can be seen, to rejoin it', plan?.join() === `Timer,${LEAKED}` && times === 2, { plan, times });
  check('soak: memory settles as usual, also after a start that was refused', usual === SETTLE_MS, usual);
  const end = await until(state, (s) => s.state === 'done' || s.state === 'stuck', 40000);
  check('soak opens and closes every app by itself', end.state === 'done' && end.apps_done === 2 && end.not_opened === 0,
    { ...end, known: undefined });
  const { results = [] } = end;
  check('soak: every round is counted, and nothing from before the run', results.length === 2 &&
    results.every((a) => a.opens === 2 && a.counted === 2 && a.worst_free === 0 && a.last_free === 0),
    results.length ? results : 'no results: the run opened nothing');

  await soak({ apps: ['Timer'], times: 50, open_ms: 60000, settle_ms: 0 });
  const { settle_ms: own } = await until(state, (s) => s.state === 'holding');
  check('soak: how long memory settles can be set', own === 0, own);
  await soak({ stop: true });
  check('soak stops halfway and closes the app', (await until(state, (s) => s.state === 'stopped', 15000)).state === 'stopped');
  await soak({ apps: ['Timer'], times: 1, open_ms: 0 });
  const { settle_ms: next } = await until(state, (s) => s.state === 'done');
  check('soak: the next run settles as usual again', next === SETTLE_MS, next);
}
