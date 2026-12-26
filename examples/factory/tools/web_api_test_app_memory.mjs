// The part of web_api_test.mjs about the memory that an app declares, on the simulator's sample app: it gets its
// buffers, or it does not open, says why in plain words and leaves nothing behind.
import { closeMessage, DEFAULT_RAM, messageOpen } from './web_api_test_memory.mjs';

const KB = 1024;
const DEFAULT_PSRAM = 4 * KB * KB;
// Of apps/sample/sample_app.cpp: at least 6 KB free with 3 KB in one piece, then these buffers in this order.
const BUFFERS = { readings: 4 * KB, filter: 4 * KB, picture: 64 * KB };
// Of core/app: what every app needs of PSRAM, the first to close again and the second free for its page.
const RESERVE = 64 * KB, PAGE = 64 * KB;
const INTERNAL = BUFFERS.readings + BUFFERS.filter;
const JUST_ENOUGH = { free: INTERNAL, largest: BUFFERS.filter };
const JUST_ENOUGH_PSRAM = RESERVE + BUFFERS.picture + PAGE;
// The figures for PSRAM are of its one large piece. LVGL takes and gives back small blocks all the time, and has the
// rest of PSRAM for them, in small pieces. So these stay true to the byte.
const psramInOnePiece = (largest) => ({ psram: DEFAULT_PSRAM, psram_largest: largest });
const BLOCKS = 4;        // the three buffers and the reserve
// What services/memory/esp/app_heap_esp.cpp asks the watch's heap for.
const INTERNAL_CAPS = 0x80c, LARGE_CAPS = 0x404;

const REFUSALS = [
  { when: 'too little memory is free', ram: { free: 6 * KB - 1, largest: 5 * KB },
    text: 'Not enough memory (5 KB free, 6 KB needed).' },
  { when: 'too little of it is in one piece', ram: { free: 40 * KB, largest: 3 * KB - 1 },
    text: 'Not enough memory in one piece (2 KB free, 3 KB needed).' },
  { when: 'its first buffer does not fit', ram: { free: 40 * KB, largest: BUFFERS.readings - 1 },
    text: 'Not enough memory for the readings (4 KB needed).', failed: { size: BUFFERS.readings, caps: INTERNAL_CAPS } },
  { when: 'its second buffer does not fit', ram: { free: INTERNAL - 1, largest: BUFFERS.readings },
    text: 'Not enough memory for the filter (4 KB needed).', failed: { size: BUFFERS.filter, caps: INTERNAL_CAPS } },
  { when: 'its last buffer does not fit', ram: DEFAULT_RAM, psram: RESERVE + BUFFERS.picture - 1,
    text: 'Not enough memory for the picture (64 KB needed).', failed: { size: BUFFERS.picture, caps: LARGE_CAPS } },
  { when: 'its buffers leave no room for its page', ram: DEFAULT_RAM, psram: JUST_ENOUGH_PSRAM - 1,
    text: 'Not enough memory for its screen (64 KB needed).' },
  { when: 'it could not be closed again', ram: DEFAULT_RAM, psram: RESERVE - 1,
    text: 'Not enough memory to open it safely (64 KB needed).', failed: { size: RESERVE, caps: LARGE_CAPS } },
  { when: 'there is not even memory for the message', ram: DEFAULT_RAM, psram: 8 * KB, isTold: false,
    text: 'Not enough memory to open it safely (64 KB needed).', failed: { size: RESERVE, caps: LARGE_CAPS } },
];

export async function testAppMemory({ call, check, waitFor }) {
  console.log('declared memory of an app');
  const watch = {
    call, check, until: waitFor,
    set: (body) => call('POST', '/api/_dev/memory', body),
    memory: async () => (await call('GET', '/api/memory')).json,
    sample: async (action) => (await call('POST', '/api/_dev/sample', { action })).json,
    closed: () => waitFor(async () => (await call('GET', '/api/_dev/sample')).json, (s) => s?.trace?.at(-1) === 'resource back'),
  };
  await letLowMemoryBeTold(watch);
  await testOpens(watch);
  for (const refusal of REFUSALS) await testRefusal(watch, refusal);
  await testRefusedInTurns(watch);
  await watch.set(DEFAULT_RAM);
}

// The figures below are low enough for the low-memory notice, which would lie over the refusals. It is told once, and
// not again before 24 KB are free in one piece.
async function letLowMemoryBeTold(watch) {
  await watch.set({ free: 40 * KB, largest: 12 * KB });
  await watch.until(() => messageOpen(watch), (open) => open, 5000);
  await closeMessage(watch);
}

async function testOpens({ check, set, memory, sample, closed }) {
  await set(JUST_ENOUGH);
  await set(psramInOnePiece(JUST_ENOUGH_PSRAM));
  for (const time of ['opens', 'opens again']) {
    const open = await sample('open');
    const whileOpen = await memory();
    check(`sample app ${time} with just enough memory, and has its three buffers`,
      open?.trace?.join(', ') === 'resource taken, build' && open.blocks === BLOCKS && whileOpen.free === JUST_ENOUGH.free - INTERNAL,
      { open, free: whileOpen.free });
    await sample('close');
    const after = await closed();
    const { free } = await memory();
    check('...which are free again after it closed', after?.blocks === 0 && free === JUST_ENOUGH.free, { after, free });
  }
  await set({ psram: DEFAULT_PSRAM });
}

const ofSample = (list) => list.filter((entry) => entry.app === 'Sample');
const countsOf = (m) => ({ refusals: 0, failures: 0, ...ofSample(m.apps)[0] });

async function testRefusal(watch, { when, ram, psram = DEFAULT_PSRAM, isTold = true, text, failed }) {
  const { call, check, set, memory, sample } = watch;
  const before = countsOf(await memory());
  await set(ram);
  await set(psramInOnePiece(psram));
  const refused = await sample('open');
  const isOnScreen = await messageOpen(watch);
  const m = await memory();
  await closeMessage(watch);
  await set({ psram: DEFAULT_PSRAM });

  check(`sample app does not open when ${when}, and leaves nothing behind`,
    refused?.trace?.join(', ') === 'resource taken, resource back' && refused.blocks === 0 && refused.on_tile === 0 &&
    m.free === ram.free, { refused, free: m.free });
  const lines = ((await call('GET', '/api/logs')).json?.lines ?? []).map((line) => line.text);
  const said = lines.filter((line) => line.startsWith("refused 'Sample'")).at(-1);
  check(`...and says why${isTold ? '' : ' in the log only'}`, isOnScreen === isTold && said === `refused 'Sample': ${text}`,
    { isOnScreen, said });

  const now = countsOf(m);
  const newest = ofSample(m.failures).sort((a, b) => b.uptime_ms - a.uptime_ms)[0];
  check(`...counted as refused, ${failed ? 'with the buffer in' : 'and nothing new in'} the list of failed allocations`,
    now.refusals === before.refusals + 1 && now.failures === before.failures + (failed ? 1 : 0) &&
    (!failed || (newest?.size === failed.size && newest.caps === failed.caps)), { before, now, newest });
}

async function testRefusedInTurns(watch) {
  const { check, set, memory, sample, closed } = watch;
  await set(DEFAULT_RAM);
  let rounds = 0;
  for (; rounds < 10; rounds++) {
    await set(psramInOnePiece(RESERVE + BUFFERS.picture - 1));
    const refused = await sample('open');
    await closeMessage(watch);
    await set({ psram: DEFAULT_PSRAM });
    const open = await sample('open');
    await sample('close');
    const after = await closed();
    if (refused?.blocks !== 0 || open?.blocks !== BLOCKS || after?.blocks !== 0) break;
  }
  const { free } = await memory();
  check('sample app refused and opened in turns 10 times leaves nothing behind', rounds === 10 && free === DEFAULT_RAM.free,
    { rounds, free });
}
