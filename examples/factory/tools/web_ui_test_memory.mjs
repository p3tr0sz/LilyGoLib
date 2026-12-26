// The memory part of web_ui_test.mjs: the Monitor's memory panel with what the watch really answers, and then with
// made-up answers for what a watch seldom shows: nothing yet, everything full, busy, away.
import { DAY_UPTIME_S, sampleDay } from './memory_sample_day.mjs';
import { TEXT } from '../web/apps/monitor/memory_words.js';

const LONG_NAME = 'An app with a very long name <b>';                 // 31 characters fit in the ledger, and no markup
const PHONE = { width: 390, height: 844, deviceScaleFactor: 2, mobile: true };
const WIDE = { width: 1720, height: 1000, deviceScaleFactor: 1, mobile: false };

// The last time was never as bad as the worst one.
const row = (app, counted, worst_free, worst_largest) => ({ app, opens: 3, refusals: 1, failures: 0, counted,
  last_free: counted ? worst_free + 512 : 0, worst_free, last_largest: counted ? worst_largest + 256 : 0, worst_largest });

const NOTHING = { uptime_s: 3, free: 90000, largest: 70000, failures: [], dropped: 0, apps: [],
  history: { every_s: 60, at_s: [], free_kb: [], largest_kb: [] } };

function fullReport() {
  const day = sampleDay();
  return { uptime_s: DAY_UPTIME_S, free: 58600, largest: 46080, dropped: 2,
    failures: Array.from({ length: 16 }, (_, i) => ({ size: 1024 * (i + 1), caps: 4, function: 'malloc', task: i ? 'wifi' : '(none)',
      app: i % 2 ? LONG_NAME : '', uptime_ms: (DAY_UPTIME_S - 60 * (16 - i)) * 1000, free: 9000, largest: 3000 })),
    apps: [row('Never', 0, 0, 0), row('Gains', 2, 2048, 0), row('Timer', 2, 0, 0), row('Alarm', 2, 0, 0), row(LONG_NAME, 2, -4096, -1024)],
    history: { every_s: 60, at_s: day.map((s) => s.at_s), free_kb: day.map((s) => s.free_kb), largest_kb: day.map((s) => s.largest_kb) } };
}

// Runs in the page before anything else: answers /api/memory from $answer, counts how often, and asks every 200 ms
// instead of every 10 s.
const FAKE_WATCH = `
  if (sessionStorage.memoryAnswer) {
    window.$answer = JSON.parse(sessionStorage.memoryAnswer);
    window.$asked = 0;
    const realFetch = window.fetch, realInterval = window.setInterval;
    window.setInterval = (work, ms, ...rest) => realInterval(work, ms === 10000 ? 200 : ms, ...rest);
    window.fetch = async (path, options) => {
      if (path !== '/api/memory') return realFetch(path, options);
      window.$asked++;
      if (window.$answer.away) throw new TypeError('Failed to fetch');
      return new Response(window.$answer.text ?? JSON.stringify(window.$answer.body), { status: window.$answer.status ?? 200 });
    };
  }`;
const BUSY = { status: 503, body: { error: 'busy', message: 'not enough memory for the report; try again' } };
const STATUS = 'document.querySelector(".mem-status").textContent';
const LISTS = 'document.querySelectorAll(".mem-lists .panel")';

export async function testMemoryPanel(page) {
  const { S, js, check } = page;
  await testRealAnswer(page);
  const { result } = await S('Page.addScriptToEvaluateOnNewDocument', { source: FAKE_WATCH });
  try {
    await testNothingYet(page);
    await testFull(page);
    await testNarrowAndWide(page);
    await testBusyAndAway(page);
    await testCutOff(page);
    await testStaysOpen(page);
  } finally {
    await js('sessionStorage.removeItem("memoryAnswer"); return true;');
    await S('Page.removeScriptToEvaluateOnNewDocument', { identifier: result.identifier });
  }
  check('Memory: no made-up answer is left', await js('return !sessionStorage.memoryAnswer;'));
}

const show = async ({ js, go }, answer) => {
  await js(`sessionStorage.memoryAnswer = ${JSON.stringify(JSON.stringify(answer))}; return true;`);
  await go('#app=monitor');
};
const answerNow = ({ js }, answer) => js(`window.$answer = ${JSON.stringify(answer)}; return true;`);
const scrollToMemory = ({ js }) => js('document.querySelector(".memory").scrollIntoView(); return true;');
const columnText = ({ js }, list, column) => js(`
  return [...${LISTS}[${list}].querySelectorAll('tbody tr')].map((row) => row.children[${column}].textContent).join('|');`);
// How many pixels of the graph are white: only the line of free memory is, not the grid.
const LINE = `(() => { const c = document.querySelector('.mem-chart'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
  let white = 0; for (let i = 0; i < d.length; i += 4) if (Math.min(d[i], d[i + 1], d[i + 2], d[i + 3]) > 240) white++; return white; })()`;

async function testRealAnswer(page) {
  const { js, waitFor, check, shot } = page;
  check('Memory: the figures of the watch', await waitFor(`!document.querySelector('.mem-lists').hidden
    && /^[\\d.]+ KB$/.test(document.querySelector('.mem-overview .stat-box b').textContent) && ${STATUS} === ''`));
  check('Memory: graph, failures and apps are there', await js(`return ${LINE} > 5 && ${LISTS}.length === 2;`));
  await scrollToMemory(page);
  await shot('10-monitor-memory');
}

async function testNothingYet(page) {
  const { js, waitFor, check, shot } = page;
  await show(page, { body: NOTHING });
  check('Memory: says that there is nothing yet', await waitFor(`${LISTS}[0]?.textContent.includes(${JSON.stringify(TEXT.noFailures)})
    && ${LISTS}[1].textContent.includes(${JSON.stringify(TEXT.noApps)})
    && document.querySelector('.mem-none').checkVisibility()
    && document.querySelector('.mem-none').textContent === ${JSON.stringify(TEXT.noHistory)}`));
  check('Memory: and shows no empty tables and no line', await js(`return !document.querySelector('.mem-lists table') && ${LINE} === 0;`));
  await scrollToMemory(page);
  await shot('10-monitor-memory-empty');
}

async function testFull(page) {
  const { js, waitFor, check, shot } = page;
  await show(page, { body: fullReport() });
  await waitFor(`${LISTS}[0]?.querySelector('tbody tr')`);
  const sizes = await columnText(page, 0, 0), apps = await columnText(page, 1, 0), changes = await columnText(page, 1, 1);
  const pieces = await columnText(page, 1, 2), last = await columnText(page, 1, 3);
  check('Memory: 16 failures, the newest first', sizes.split('|').length === 16 && sizes.startsWith('16 KB|15 KB') && sizes.endsWith('|1 KB'), sizes);
  check('Memory: a failure without task or app', (await columnText(page, 0, 1)).endsWith('wifi|–') && (await columnText(page, 0, 2)).endsWith('|none'));
  check('Memory: when it was, and how many were not recorded', (await columnText(page, 0, 3)).startsWith('1 min ago|2 min ago')
    && await js(`return ${LISTS}[0].textContent.includes('2 more were not recorded.');`));
  check('Memory: the app that lost most first, the never measured one last', apps === `${LONG_NAME}|Alarm|Timer|Gains|Never`, apps);
  check('Memory: changes in words, none for the never measured one', changes === '-4 KB|0 B|0 B|+2 KB|–', changes);
  check('Memory: the worst change of the largest piece', pieces === '-1 KB|0 B|0 B|0 B|–', pieces);
  check('Memory: and the last change beside the worst', last === '-3.5 KB|+512 B|+512 B|+2.5 KB|–', last);
  check('Memory: with history nothing covers the graph', await js('return !document.querySelector(".mem-none").checkVisibility();'));
  await testPointing(page);
  await scrollToMemory(page);
  await shot('10-monitor-memory-full');
}

async function testPointing({ js, check }) {
  const pointAt = (part) => js(`
    const canvas = document.querySelector('.mem-chart'), box = canvas.getBoundingClientRect();
    canvas.dispatchEvent(new PointerEvent('pointermove', { clientX: box.left + box.width * ${part}, bubbles: true }));
    return document.querySelector('.mem-pointed').textContent;`);
  const figures = await pointAt(0.999), night = await pointAt(0.65);
  check('Memory: pointing at the graph tells time and figures', /^just now|^\d+ min ago: \d+ KB free, \d+ KB in one piece$/.test(figures), figures);
  check('Memory: pointing at the night says the watch slept', night === '8 h ago: the watch slept or was off', night);
  check('Memory: pointing elsewhere takes it back', await js(`
    document.querySelector('.mem-chart').dispatchEvent(new PointerEvent('pointerleave'));
    return document.querySelector('.mem-pointed').textContent === '';`));
}

async function testNarrowAndWide(page) {
  const { S, js, check, shot } = page;
  const fits = () => js(`const tool = document.querySelector('.tool.monitor'), width = tool.clientWidth;
    return tool.scrollWidth <= width && document.querySelector('.mem-chart').getBoundingClientRect().width <= width;`);
  for (const [name, size] of Object.entries({ narrow: PHONE, wide: WIDE })) {
    await S('Emulation.setDeviceMetricsOverride', size);
    await js('await new Promise((done) => setTimeout(done, 300)); return true;');
    check(`Memory: fits a ${name} window`, await fits() && await js(`return ${LINE} > 200;`));
    await scrollToMemory(page);
    await shot(`10-monitor-memory-${name}`);
  }
  await S('Emulation.clearDeviceMetricsOverride');
}

async function testBusyAndAway(page) {
  const { js, waitFor, check, shot } = page;
  const says = (text) => waitFor(`${STATUS} === ${JSON.stringify(text)}`);
  const contentShown = () => js('return document.querySelector(".mem-lists").checkVisibility() && document.querySelector(".mem-chart").checkVisibility();');
  await show(page, BUSY);
  check('Memory: a busy watch says so', await says(TEXT.busy) && !(await contentShown()));
  await scrollToMemory(page);
  await shot('10-monitor-memory-busy');
  await answerNow(page, { body: fullReport() });
  check('Memory: and shows everything once it is not', await says('') && await contentShown());
  await answerNow(page, BUSY);
  check('Memory: busy later keeps what is there', await says(TEXT.busy) && await contentShown());
  await answerNow(page, { away: true });
  check('Memory: a watch that is away says so', await says('The watch is not answering. Trying again.') && await contentShown());
  await answerNow(page, { body: { ...fullReport(), history: undefined } });
  const incomplete = 'The answer of the watch is not complete. Trying again.';
  check('Memory: an answer without its history says so', await says(incomplete) && await contentShown());
  await answerNow(page, { body: { ...fullReport(), failures: [null] } });
  check('Memory: an answer that cannot be shown is not passed over in silence',
    await says('The answer of the watch cannot be shown. Trying again.'));
  await answerNow(page, { body: NOTHING });
  check('Memory: and is asked again', await says('') && await waitFor('!document.querySelector(".mem-lists table")'));
}

async function testCutOff(page) {
  const { waitFor, check } = page;
  await show(page, { text: JSON.stringify(fullReport()).slice(0, 900) });
  check('Memory: a first answer that was cut off says so', await waitFor(`${STATUS} === 'The answer of the watch is not complete. Trying again.'`));
}

async function testStaysOpen(page) {
  const { js, waitFor, check } = page;
  await show(page, { body: fullReport() });
  await waitFor(`${LISTS}[0]?.querySelector('tbody tr')`);
  const nodes = () => js('return document.querySelectorAll(".memory *").length;');
  const before = await nodes();
  await js('window.$asked = 0; return true;');
  check('Memory: 20 refreshes later the page has not grown', await waitFor('window.$asked >= 20', 15000) && (await nodes()) === before, before);
  await js('document.querySelector(".win .close, .win [aria-label=Close]")?.click(); return true;');
  await waitFor('!document.querySelector(".memory")');
  const asked = await js('return window.$asked;');
  await js('await new Promise((done) => setTimeout(done, 1000)); return true;');
  check('Memory: closed, it asks no more', await js('return !document.querySelector(".memory");') && (await js('return window.$asked;')) <= asked, asked);
}
