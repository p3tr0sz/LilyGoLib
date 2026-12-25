// Unit tests of patient_request.mjs, with a clock that only moves when somebody waits. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { patiently } from './patient_request.mjs';
import { fakeClock } from './fake_clock.mjs';

const answer = (status) => Object.assign(new Error(`status ${status}`), { status });
const noAnswer = () => new Error('fetch failed');

// Fails with each of `errors` in turn, then answers.
function watch(errors) {
  const left = [...errors];
  const request = async () => { request.asked++; if (left.length) throw left.shift(); return 'answer'; };
  request.asked = 0;
  return request;
}
const ask = (request, options) => patiently(request, { everyMs: 10, limitMs: () => 100, clock: fakeClock(), ...options });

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

test('a watch that stays busy is given up at the time limit, with its last error', async () => {
  const clock = fakeClock();
  await assert.rejects(ask(watch(Array(1000).fill(answer(503))), { clock }), { status: 503 });
  assert.equal(clock.now(), 100);
});

test('the time limit may change while waiting', async () => {
  const clock = fakeClock();
  await assert.rejects(ask(watch(Array(1000).fill(noAnswer())), { clock, limitMs: () => (clock.now() < 50 ? 100 : 200) }));
  assert.equal(clock.now(), 200);
});

test('every wait is told, with its reason and the time gone by', async () => {
  const waits = [];
  await ask(watch([answer(503), noAnswer()]), { onWait: (error, waited) => waits.push([error.message, waited]) });
  assert.deepEqual(waits, [['status 503', 0], ['fetch failed', 10]]);
});
