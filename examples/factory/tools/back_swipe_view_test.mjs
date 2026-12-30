#!/usr/bin/env node
// What shows under a page while a finger moves it aside: the screen that comes next, and never the watch face in between.
//
//   node tools/back_swipe_view_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { Checks, looksLike, sleep, withFreshWatch } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const WIDTH = 502, SEEN = 150;                         // the page is further to the right than that
const SETTLED_MS = 1500, HELD_MS = 1200;
const checks = new Checks();

// The left part of a picture.
function leftOf(picture) {
  const line = WIDTH * 2, rows = [];
  for (let at = 0; at < picture.length; at += line) rows.push(picture.subarray(at, at + SEEN * 2));
  return Buffer.concat(rows);
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  const after = async (touch, name) => { await touch; await sleep(SETTLED_MS); return watch.picture(name); };
  await watch.wake();
  await sleep(SETTLED_MS);
  const categories = await after(watch.swipe(250, 380, 250, 60), 'categories');
  const category = await after(watch.tap(250, 140), 'category');
  await after(watch.tap(250, 140), 'app');
  checks.check('an app is open', await watch.openApp(), 'none');

  for (const [page, under] of [['app', category], ['category', categories]]) {
    await watch.bentSwipe([60, 250], [260, 250], HELD_MS, [330, 250]);
    await sleep(HELD_MS * 0.7);
    const held = await watch.picture(`${page} held`);
    checks.check(`under the ${page} is what comes next`, looksLike(leftOf(held), leftOf(under)), 'something else');
    await sleep(HELD_MS);
    checks.check(`...and it comes when the ${page} is gone`, looksLike(await watch.picture(`${page} gone`), under), 'something else');
  }
});
checks.exit();
