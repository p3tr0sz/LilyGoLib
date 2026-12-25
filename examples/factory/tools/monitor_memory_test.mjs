// The logic of the desktop's memory panel (web/apps/monitor/memory_*.js), without a browser. The cases in
// apps/monitor/tests/memory_page_cases.tsv are checked for the watch's code too (memory_page_cases_test.cpp).
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { sampleDay, DAY_UPTIME_S } from './memory_sample_day.mjs';
import { createMockMemory } from './web_mock_memory.mjs';
import { columnAge, memoryGraph } from '../web/apps/monitor/memory_graph.js';
import * as words from '../web/apps/monitor/memory_words.js';

const list = (text) => text.split('|').filter(Boolean);
const numbers = (text) => text.split(':').map(Number);
const figures = (column) => (column ? `${column.free}:${column.largest}` : '-');

function historyOf(samples) {
  return { every_s: 60, at_s: samples.map((s) => s.at_s), free_kb: samples.map((s) => s.free_kb),
    largest_kb: samples.map((s) => s.largest_kb) };
}

function inStretches(columns) {
  const found = [];
  for (const text of columns.map(figures)) {
    if (found.at(-1)?.text === text) found.at(-1).count++; else found.push({ text, count: 1 });
  }
  return found.map(({ text, count }) => `${count}x${text}`).join('|');
}

// The answer of the watch at that time, with these figures now.
const answer = (samples, uptime_s, { free_kb, largest_kb } = samples.at(-1)) => (
  { uptime_s, free: free_kb * 1024 + 1023, largest: largest_kb * 1024, history: historyOf(samples) });

function graphFields(now, samples) {
  const sample = (text) => { const [at_s, free_kb, largest_kb] = numbers(text); return { at_s, free_kb, largest_kb }; };
  const { hours, top, lowest, columns } = memoryGraph(answer(list(samples).map(sample), sample(now).at_s, sample(now)), 120);
  return [String(hours), String(top), figures(lowest), inStretches(columns)];
}

function orderedNames(apps) {
  const rows = list(apps).map((app) => app.split(':')).map(([app, counted, free, largest]) => (
    { app, counted: +counted, worst_free: +free, worst_largest: +largest }));
  return [words.worstFirst(rows).map((row) => row.app).join('|')];
}

const RUN = {
  text: (key) => [words.TEXT[key]],
  amount: (bytes) => [words.amount(+bytes)],
  change: (bytes) => [words.change(+bytes)],
  age: (seconds) => [words.age(+seconds)],
  failure_age: (uptimeS, uptimeMs) => [String(words.failureAge(+uptimeS, +uptimeMs))],
  not_recorded: (count) => [words.notRecorded(+count)],
  order: orderedNames,
  graph: graphFields,
};

const cases = readFileSync(new URL('../apps/monitor/tests/memory_page_cases.tsv', import.meta.url), 'utf8').split('\n')
  .filter((line) => line && !line.startsWith('#')).map((line) => line.split('\t'));

for (const [name, run] of Object.entries(RUN)) {
  test(`${name}: as the shared cases say`, () => {
    const mine = cases.filter(([of]) => of === name);
    assert.ok(mine.length > 1);
    for (const [, ...fields] of mine) assert.deepEqual(run(...fields.slice(0, run.length)), fields.slice(run.length), fields.join(' '));
  });
}

test('the shared cases hold every text and no function nobody runs', () => {
  assert.deepEqual(cases.filter(([of]) => of === 'text').map(([, key]) => key), Object.keys(words.TEXT));
  assert.deepEqual([...new Set(cases.map(([of]) => of))].sort(), Object.keys(RUN).sort());
});

test('a day in twice as many columns as on the watch still shows its one bad minute and the night', () => {
  const graph = memoryGraph(answer(sampleDay(), DAY_UPTIME_S));
  assert.equal(graph.columns.length, 240);
  assert.equal(graph.hours, 24);
  assert.deepEqual(graph.lowest, { free: 21, largest: 9 });
  assert.equal(graph.columns.filter((column) => column?.largest === 9).length, 1);
  const night = graph.columns.filter((column) => !column).length;
  assert.ok(night >= 69 && night <= 70, `${night} empty columns for 7 hours of 6 minutes each`);
});

test('the mock device reads now what its history ends with', () => {
  const memory = createMockMemory(() => 0, () => '').report();
  assert.deepEqual([memory.free, memory.largest], [memory.history.free_kb.at(-1) * 1024, memory.history.largest_kb.at(-1) * 1024]);
});

test('the age of a column is that of its middle', () => {
  const graph = memoryGraph(answer([{ at_s: 0, free_kb: 1, largest_kb: 1 }], 30));
  assert.equal(columnAge(graph, 239), 8);                     // 15 s wide
  assert.equal(columnAge(graph, 0), 3593);
});

test('sorting leaves the report as it was', () => {
  const apps = [{ app: 'B', counted: 1, worst_free: 0, worst_largest: 0 }, { app: 'A', counted: 1, worst_free: -1, worst_largest: 0 }];
  words.worstFirst(apps);
  assert.equal(apps[0].app, 'B');
});

test('a task without a name is left out', () => {
  assert.deepEqual(['wifi', '(none)', ''].map((task) => words.taskName({ task })), ['wifi', '', '']);
});

test('no history says so instead of figures', () => {
  assert.equal(words.lowest(memoryGraph(answer([], 100, { free_kb: 90, largest_kb: 70 }))), words.TEXT.noHistory);
  assert.equal(words.lowest({ lowest: { free: 0, largest: 0 } }), 'Lowest: 0 KB, 0 KB in one piece');
});
