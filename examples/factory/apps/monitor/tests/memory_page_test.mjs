#!/usr/bin/env node
// The memory page of the watch, in the simulator: it says when there is nothing yet and when there is no memory for
// it, shows itself anew without a touch, shows a full day with 16 failures, and leaves nothing behind however it is
// closed. macOS only (tools/simulator_faults.mjs, heap).
//
//   node apps/monitor/tests/memory_page_test.mjs <simulator binary> <port> [<folder for pictures>]
import { execFileSync } from 'node:child_process';
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { sampleDay } from '../../../tools/memory_sample_day.mjs';
import { SimulatorFaults } from '../../../tools/simulator_faults.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const ROUNDS = 20;
const SETTLED_MS = 1500;
const TOAST_IS_GONE_MS = 2500;
const REFRESH_MS = 5000;
const MEMORY_ROW = [250, 350];                    // with Monitor scrolled to its end
const PAGE_ROOM = 192 * 1024;                     // kMemoryPageRoom
const COPY_ROOM = 32 * 1024;                      // what services/memory asks for before it copies
const SMALLEST_LOOKED_AT = 256;                   // the page's own object and its timer are bigger

const MOST_ROWS = 16 + 64;                        // failures and apps
const SCREEN_WIDTH = 502, TITLE_HEIGHT = 57, GRAPH_TOP = 160, GRAPH_END = 290;

const checks = new Checks();
const faults = new SimulatorFaults();
const set = (watch, body) => watch.call('POST', '/api/_dev/memory', body);
const back = (watch) => watch.swipe(40, 220, 470, 220);
const scroll = async (watch) => { await watch.swipe(490, 330, 490, 130); await sleep(SETTLED_MS); };

// Of a picture() of the page at its top. The graph moves on with the clock.
function aroundGraph(pixels) {
  const row = (y) => (y - TITLE_HEIGHT) * SCREEN_WIDTH * 2;
  return Buffer.concat([pixels.subarray(0, row(GRAPH_TOP)), pixels.subarray(row(GRAPH_END))]);
}

// {size: how many} of the simulator's blocks outside LVGL. The system's own small ones come and go by the hundred.
function bigBlocks(watch) {
  const text = execFileSync('heap', ['-s', String(watch.sim.pid)], { encoding: 'utf8', maxBuffer: 1 << 28 });
  const sizes = [.../^All zones: .*$/m.exec(text)[0].matchAll(/([\d.]+)(KB)?\[(\d+)\]/g)];
  return Object.fromEntries(sizes.map(([, size, kb, count]) => [size * (kb ? 1024 : 1), +count]).filter(([size]) => size >= SMALLEST_LOOKED_AT));
}

async function openMonitorAtEnd(watch) {
  await watch.launch('Monitor');
  await sleep(SETTLED_MS);
  for (let i = 0; i < 5; i++) await scroll(watch);
}

async function openMemory(watch) {
  await watch.tap(...MEMORY_ROW);
  await sleep(SETTLED_MS);
}

async function closeAll(watch) {
  for (let i = 0; i < 6 && (await watch.openApp()); i++) {
    await back(watch);
    await sleep(900);
  }
}

async function firstLook(watch) {
  await openMonitorAtEnd(watch);
  const monitor = await watch.picture('watch way in');
  const closed = await faults.lvglUse();
  await openMemory(watch);
  const emptyPage = (await faults.lvglUse()).bytes - closed.bytes;
  const page = await watch.picture('watch empty 1');
  checks.check('the row opens the page', !looksLike(page, monitor), 'the screen is as before');
  await scroll(watch);
  await scroll(watch);
  await watch.picture('watch empty 2');
  await back(watch);
  await sleep(SETTLED_MS);
  checks.check('back shows Monitor again, where it was', looksLike(await watch.picture('back'), monitor), 'another screen');
  checks.check('and the app is still open', (await watch.openApp()) === 'Monitor', await watch.openApp());
  return { monitor, emptyPage };
}

async function refreshesByItself(watch) {
  await set(watch, { free: 81920, largest: 61440 });
  await openMemory(watch);
  const before = await watch.picture('before a refresh');
  await faults.moveClock(REFRESH_MS);
  await sleep(500);
  checks.check('a refresh without news leaves every pixel', aroundGraph(await watch.picture('no news')).equals(aroundGraph(before)), 'the screen changed');
  await set(watch, { free: 51200, largest: 30720 });
  await faults.moveClock(REFRESH_MS);
  await sleep(500);
  checks.check('a refresh shows the news', !looksLike(await watch.picture('news'), before), 'the screen is as before');
}

// Goes on with the open page, and leaves it closed.
async function saysWhenThereIsNoRoom(watch, monitor) {
  const fine = await watch.picture('fine');
  for (const [what, bytes] of Object.entries({ 'the page': PAGE_ROOM, 'the copy': COPY_ROOM })) {
    faults.refuseBlocksOf(bytes);
    await faults.moveClock(REFRESH_MS);
    await sleep(500);
    checks.check(`without room for ${what} the open page says so`, !looksLike(await watch.picture(`watch busy ${what}`), fine), 'as before');
    faults.refuseNothing();
    await faults.moveClock(REFRESH_MS);
    await sleep(500);
    checks.check('and shows its figures again when there is room', looksLike(aroundGraph(await watch.picture('room again')), aroundGraph(fine)), 'another screen');
  }
  await back(watch);
  await sleep(SETTLED_MS);
  faults.refuseBlocksOf(PAGE_ROOM);
  await watch.tap(...MEMORY_ROW);
  await sleep(500);
  checks.check('without room the page does not open but a message says why', !looksLike(await watch.picture('watch no room'), monitor),
    'nothing happened');
  await sleep(TOAST_IS_GONE_MS);
  checks.check('and Monitor is as it was', looksLike(await watch.picture('after no room'), monitor), 'another screen');
  faults.refuseNothing();
  await closeAll(watch);
}

async function fillADay(watch) {
  let last = 0;
  for (const { at_s, free_kb, largest_kb } of sampleDay()) {
    await set(watch, { free: free_kb * 1024 + 300, largest: largest_kb * 1024 + 100 });
    await faults.moveClock((at_s - last) * 1000);
    last = at_s;
  }
}

async function openAndCloseApps(watch) {
  await set(watch, { settle_ms: 0 });
  const losses = { 'BLE Scanner': -4096, Timer: 0, Settings: 2048, 'WiFi Analyzer': -312, Stopwatch: -1024, 'QR Code': 0 };
  for (const [app, lost] of Object.entries(losses)) {
    await set(watch, { free: 90000, largest: 70000 });
    await sleep(300);
    await watch.launch(app);
    await sleep(900);
    if (app === 'BLE Scanner') for (let i = 1; i <= 12; i++) await set(watch, { fail: { size: 700 * i, caps: 4 } });
    await sleep(1100);
    await set(watch, { free: 90000 + lost, largest: 70000 + (lost < 0 ? -2048 : 0) });
    await closeAll(watch);
    await sleep(500);
  }
  for (let i = 1; i <= 4; i++) await set(watch, { fail: { size: 100000 * i, caps: 4 } });
  await sleep(1500);
}

async function showsEverything(watch, emptyPage) {
  const memory = await (await watch.call('GET', '/api/memory')).json();
  checks.check('a day of samples, 16 failures and some apps to show', memory.history.at_s.length > 1000
    && memory.failures.length === 16 && memory.apps.length >= 6, [memory.history.at_s.length, memory.failures.length, memory.apps.length]);
  await openMonitorAtEnd(watch);
  const closed = await faults.lvglUse();
  await openMemory(watch);
  const row = ((await faults.lvglUse()).bytes - closed.bytes - emptyPage) / (memory.failures.length + memory.apps.length);
  const longest = Math.round(emptyPage + row * MOST_ROWS);
  checks.check('the longest page fits the room it asks for', row > 100 && longest < PAGE_ROOM, `${longest} of ${PAGE_ROOM} bytes`);
  console.log(`       ${emptyPage} bytes when empty, ${Math.round(row)} for a row, ${longest} for the longest page`);
  let last = await watch.picture('watch full 1'), pages = 1;
  for (; pages < 20; pages++) {
    await scroll(watch);
    const next = await watch.picture(`watch full ${pages + 1}`);
    if (looksLike(next, last)) break;
    last = next;
  }
  checks.check('the page scrolls to its end', pages > 6 && pages < 20, `${pages} screens`);
  await closeAll(watch);
}

// One way to close the open page each: at once while it slides in, just after a refresh, in the middle of one, and
// with the Monitor under it by the next app.
const WAYS_TO_CLOSE = [
  async (watch) => { await watch.tap(...MEMORY_ROW); await back(watch); },
  async (watch) => { await openMemory(watch); await faults.moveClock(REFRESH_MS); await back(watch); },
  async (watch) => { await openMemory(watch); await back(watch); await sleep(100); await faults.moveClock(REFRESH_MS); },
  async (watch) => { await openMemory(watch); await watch.launch('Timer'); },
];

async function leavesNothingBehind(watch) {
  const round = async (i) => {
    await openMonitorAtEnd(watch);
    await WAYS_TO_CLOSE[i % WAYS_TO_CLOSE.length](watch);
    await sleep(SETTLED_MS);
    await closeAll(watch);
    watch.mustRun();
  };
  for (let i = 0; i < WAYS_TO_CLOSE.length; i++) await round(i);           // what is kept for good is there after these
  await faults.moveClock(REFRESH_MS);
  await sleep(SETTLED_MS);
  const before = await faults.lvglUse(), bigBefore = bigBlocks(watch);
  for (let i = 0; i < ROUNDS; i++) await round(i);
  await faults.moveClock(REFRESH_MS);                                      // a timer left behind would run now
  await sleep(SETTLED_MS);
  const after = await faults.lvglUse(), bigAfter = bigBlocks(watch);
  const told = `${JSON.stringify(before)} before, ${JSON.stringify(after)} after`;
  checks.check(`closed ${ROUNDS} times in ${WAYS_TO_CLOSE.length} ways, no timer is left`, after.timers === before.timers, told);
  // Less than one block a round: other parts of the screen, such as the clock, may differ by a few.
  checks.check('and nothing on the screen', after.blocks - before.blocks < ROUNDS / 2, told);
  const grown = Object.keys(bigAfter).filter((size) => bigAfter[size] - (bigBefore[size] ?? 0) >= ROUNDS / 4);
  checks.check('and no object', !grown.length, grown.map((size) => `${size} bytes: ${bigBefore[size] ?? 0} before, ${bigAfter[size]} after`));
  console.log(`       ${told}`);
}

try {
  await withFreshWatch({ program, port, pictures }, async (watch) => {
    await watch.call('POST', '/api/input', { type: 'button', name: 'wake' });
    const { monitor, emptyPage } = await firstLook(watch);
    await refreshesByItself(watch);
    await saysWhenThereIsNoRoom(watch, monitor);
    await fillADay(watch);
    await openAndCloseApps(watch);
    await showsEverything(watch, emptyPage);
    await leavesNothingBehind(watch);
  });
} finally {
  faults.end();
}
checks.exit();
