// Unit tests of left_behind.mjs, on a made-up watch: which apps it finds. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { blocksAtRest, faultOfApp } from './left_behind.mjs';

const REST = 996, SLIDING = 4;

// `leaves`: the blocks that the app leaves behind at its first opening, its second and so on.
function watchWith(leaves, { opens = true, closesAt = [25, 220] } = {}) {
  let app = '', blocks = REST, sliding = 0, openings = 0;
  return {
    sleep: async () => {},
    state: async () => ({ app, lvgl_blocks: blocks + (sliding-- > 0 ? SLIDING : 0) }),
    launch: async (name) => { if (opens) app = name; },
    swipe: async (x, y) => {
      if (!app || !closesAt.includes(y)) return;
      app = '';
      blocks += leaves[openings++];
      sliding = 4;
    },
  };
}

test('an app that leaves nothing has no fault', async () => {
  assert.equal(await faultOfApp(watchWith([0, 0, 0]), 'Timer'), '');
});

test('an app that leaves one block each time is found', async () => {
  assert.equal(await faultOfApp(watchWith([1, 1, 1]), 'Timer'), 'blocks of LVGL after each time: 997, 998, 999');
});

test('what an app keeps from its first opening is no fault', async () => {
  assert.equal(await faultOfApp(watchWith([7, 0, 0]), 'Timer'), '');
});

for (const leaves of [[0, 1, 0], [0, 0, 1]]) {
  test(`a block left behind later is found: ${leaves}`, async () => {
    assert.match(await faultOfApp(watchWith(leaves), 'Timer'), /996, 99[67], 997/);
  });
}

test('a block left behind is found when the app gives back what it kept from its first opening', async () => {
  assert.equal(await faultOfApp(watchWith([8, -8, 1]), 'Timer'), 'blocks of LVGL after each time: 1004, 996, 997');
});

test('an app that gives back what it kept has no fault', async () => {
  assert.equal(await faultOfApp(watchWith([8, -8, 0]), 'Timer'), '');
});

test('an app that does not open is a fault', async () => {
  assert.equal(await faultOfApp(watchWith([], { opens: false }), 'Timer'), 'it does not open');
});

test('an app whose title bar does not take the swipe is closed on its page', async () => {
  assert.equal(await faultOfApp(watchWith([0, 0, 0], { closesAt: [220] }), 'Timer'), '');
});

test('an app that does not close ends the run', async () => {
  await assert.rejects(faultOfApp(watchWith([], { closesAt: [] }), 'Mic'), /Mic does not close/);
});

test('a watch that does not say how many blocks there are is a fault', async () => {
  const watch = watchWith([0, 0, 0]);
  const state = async () => ({ app: (await watch.state()).app });
  assert.match(await faultOfApp({ ...watch, state }, 'Timer'), /blocks of LVGL/);
});

test('a number that was missing for a moment does not count as rest', async () => {
  const answers = [undefined, undefined, undefined, undefined, undefined, undefined, 1000, 1000, 996, 996, 996, 996, 996, 5];
  assert.equal(await blocksAtRest(async () => ({ lvgl_blocks: answers.shift() }), async () => {}), 996);
});
