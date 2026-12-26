// Unit tests of soak_session.mjs: starting, rejoining, following and judging a run. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { fakeClock } from './fake_clock.mjs';
import { follow, lastRun, startOrRejoin, verdict } from './soak_session.mjs';

const plan = { apps: ['Timer', 'NFC'], times: 2, open_ms: 0 };
const status = (code) => Object.assign(new Error(`status ${code}`), { status: code });

// `going`: the plan of a run that is going on already. `answer`: to a start.
function fakeWatch({ going, states = [], answer = {} } = {}) {
  const started = [];
  return {
    started,
    async post(path, body) { if (going) throw status(409); started.push(body); return answer; },
    async get() { return going ? { state: 'holding', ...going, plan: going.apps } : states.shift(); },
  };
}

test('a run is started with the plan', async () => {
  const watch = fakeWatch(), said = [];
  await startOrRejoin(watch, plan, (line) => said.push(line));
  assert.deepEqual(watch.started, [plan]);
  assert.deepEqual(said, ['2 apps, 2 times each']);
});

test('how long the watch waits is told as the watch says it, not as it was asked for', async () => {
  const said = [], say = (line) => said.push(line);
  await startOrRejoin(fakeWatch({ answer: { settle_ms: 15000 } }), plan, say);
  await startOrRejoin(fakeWatch({ going: { ...plan, settle_ms: 15000 } }), { ...plan, settle_ms: 5000 }, say);
  assert.deepEqual(said, ['2 apps, 2 times each, memory compared 15 s after each close',
    'rejoined the run going on: 2 apps, 2 times each, memory compared 15 s after each close']);
});

test('a run going on for the same apps is rejoined, in whatever order, and its rounds are told', async () => {
  const said = [];
  await startOrRejoin(fakeWatch({ going: { apps: ['NFC', 'Timer'], times: 20 } }), plan, (line) => said.push(line));
  assert.deepEqual(said, ['rejoined the run going on: 2 apps, 20 times each']);
});

for (const apps of [['Timer'], ['Timer', 'NFC', 'Mic'], ['Timer', 'Mic']]) {
  test(`a run going on for ${apps.join(' and ')} is not taken for this one`, async () => {
    await assert.rejects(startOrRejoin(fakeWatch({ going: { apps, times: 2 } }), plan), /other apps is going on .*--stop/);
  });
}

test('any other refusal is passed on', async () => {
  const watch = { post: async () => { throw status(404); } };
  await assert.rejects(startOrRejoin(watch, plan), { status: 404 });
});

test('a run is followed to its end, one line per app', async () => {
  const at = (state, app, done) => ({ state, app, apps_done: done, apps: 2 });
  const states = [at('waiting', 'Timer', 0), at('holding', 'Timer', 0), at('closing', 'NFC', 1), at('done', 'NFC', 2)];
  const said = [], clock = fakeClock();
  const end = await follow(fakeWatch({ states }), { say: (line) => said.push(line), clock });
  assert.equal(end.state, 'done');
  assert.equal(clock.now(), 3 * 3000, 'it looks every 3 s');
  assert.deepEqual(said, ['  1/2  Timer', '  2/2  NFC']);
});

test('a run that ends stuck, stopped or with a restart ends the following', async () => {
  for (const state of ['stuck', 'stopped', 'idle']) {
    const end = await follow(fakeWatch({ states: [{ state, app: '', apps_done: 0, apps: 0 }] }), { say() {}, clock: fakeClock() });
    assert.equal(end.state, state);
  }
});

test('the last run is shown whether it has ended or not, and none is started', async () => {
  const done = { state: 'done', app: 'NFC', apps_done: 2, apps: 2 };
  const holding = { state: 'holding', app: 'NFC', apps_done: 1, apps: 2 };
  for (const states of [[done], [holding, holding, done]]) {
    const watch = fakeWatch({ states });
    assert.equal(await lastRun(watch, { say() {}, clock: fakeClock() }), done);
    assert.deepEqual(watch.started, []);
  }
});

test('without a run there is nothing to show', async () => {
  const watch = fakeWatch({ states: [{ state: 'idle', app: '', apps_done: 0, apps: 0 }] });
  await assert.rejects(lastRun(watch, { say() {}, clock: fakeClock() }), /no run to show/);
});

test('a restart while the last run is followed is no missing run: it did not finish', async () => {
  const states = [{ state: 'holding', app: 'NFC', apps_done: 1, apps: 2 }, { state: 'idle', app: '', apps_done: 0, apps: 0 }];
  const end = await lastRun(fakeWatch({ states }), { say() {}, clock: fakeClock() });
  assert.deepEqual(verdict(end, 1024), { lines: ['the run did not finish: the watch restarted'], good: false });
});

const row = (app, worst_free, counted = 2) => ({ app, worst_free, counted });
const ended = (state, results, app = 'NFC') => ({ state, app, plan: plan.apps, results });

test('a finished run in which nothing was left behind is good', () => {
  assert.deepEqual(verdict(ended('done', [row('Timer', -1024), row('NFC', 0)]), 1024), { lines: [], good: true });
});

test('an app over the threshold is not good', () => {
  const { lines, good } = verdict(ended('done', [row('Timer', -1025), row('NFC', 0)]), 1024);
  assert.deepEqual([lines, good], [['OVER 1024 bytes: Timer left 1025'], false]);
});

test('an app that was never counted is told but is no failure', () => {
  const { lines, good } = verdict(ended('done', [row('Timer', -9999, 0)]), 1024);
  assert.deepEqual([lines, good], [['never counted (refused, or interrupted): Timer, NFC'], true]);
});

test('a build that gives no results is too old to judge, and not good', () => {
  assert.deepEqual(verdict(ended('done', undefined), 1024),
    { lines: ['cannot judge the run: the build on the watch is too old, it gives no results'], good: false });
});

test('a run that did not finish is not good and says why', () => {
  assert.deepEqual(verdict(ended('stuck', [row('Timer', 0), row('NFC', 0)]), 1024),
    { lines: ['the run did not finish: stuck at NFC'], good: false });
  assert.deepEqual(verdict({ state: 'idle', app: '', plan: [], results: [] }, 1024),
    { lines: ['the run did not finish: the watch restarted'], good: false });
});
