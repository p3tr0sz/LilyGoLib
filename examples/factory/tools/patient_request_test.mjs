// Unit tests of patient_request.mjs, with a clock that only moves when somebody waits. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { isBusy, isBusyOrAway, patiently } from './patient_request.mjs';

const answer = (status) => Object.assign(new Error(`status ${status}`), { status });
const noAnswer = () => new Error('fetch failed');

function fakeClock() {
  let ms = 0;
  return { now: () => ms, pause: async (wait) => { ms += wait; } };
}

// Fails with each of `errors` in turn, then answers.
function watch(errors) {
  const left = [...errors];
  const request = async () => { request.asked++; if (left.length) throw left.shift(); return 'answer'; };
  request.asked = 0;
  return request;
}
const ask = (request, mayPass = isBusyOrAway, clock = fakeClock()) =>
  patiently(request, { mayPass, everyMs: 10, limitMs: 100, clock });

test('a busy watch is asked again until it answers', async () => {
  const request = watch([answer(503), answer(503)]);
  assert.equal(await ask(request), 'answer');
  assert.equal(request.asked, 3);
});

test('a watch without network is asked again', async () => {
  assert.equal(await ask(watch([noAnswer(), answer(503), noAnswer()])), 'answer');
});

for (const status of [400, 401, 404, 409, 500]) {
  test(`${status} is final`, async () => {
    const request = watch([answer(status)]);
    await assert.rejects(ask(request), { status });
    assert.equal(request.asked, 1);
  });
}

test('a request that must not be sent twice is repeated only when the watch said it was busy', async () => {
  assert.equal(await ask(watch([answer(503)]), isBusy), 'answer');
  const lost = watch([noAnswer()]);
  await assert.rejects(ask(lost, isBusy), /fetch failed/);
  assert.equal(lost.asked, 1);
});

test('a watch that stays busy is given up at the time limit, with its last error', async () => {
  const clock = fakeClock();
  const request = watch(Array(1000).fill(answer(503)));
  await assert.rejects(ask(request, isBusyOrAway, clock), { status: 503 });
  assert.equal(clock.now(), 100);
});
