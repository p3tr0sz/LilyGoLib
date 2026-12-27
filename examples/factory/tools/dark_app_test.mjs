#!/usr/bin/env node
// The display goes dark over an open app after its timeout. What lights it again presses nothing, the app is told and
// goes on, and nothing that has to be seen stays in the dark. About ten minutes, half of them waiting: a scene can be
// run alone.
//
//   node tools/dark_app_test.mjs <simulator binary> <port> [<folder for pictures> [<scene>...]]
// Not in run_checks.sh: needs a simulator.
import { ALONE_SCENES } from './dark_alone_scenes.mjs';
import { LEVEL_SCENES, LEVEL_SCENES_WITH_SETTINGS } from './dark_level_scenes.mjs';
import { LIT_SCENES, LIT_SCENES_WITH_SETTINGS } from './dark_lit_scenes.mjs';
import { TOUCH_SCENES } from './dark_touch_scenes.mjs';
import { onFreshWatch, onWatchThatHas } from './dark_watch.mjs';
import { Checks } from './fresh_watch.mjs';

const [program, port, pictures = null, ...only] = process.argv.slice(2);
const SIMULATOR = { program, port, pictures };
const checks = new Checks();

const withFresh = (scenes) => Object.fromEntries(Object.entries(scenes)
  .map(([name, scene]) => [name, () => onFreshWatch(SIMULATOR, checks)(scene)]));
const withSettings = (scenes) => Object.fromEntries(Object.entries(scenes)
  .map(([name, scene]) => [name, () => scene(onWatchThatHas(SIMULATOR, checks))]));
const RUNS = { ...withFresh({ ...TOUCH_SCENES, ...LEVEL_SCENES, ...LIT_SCENES }),
  ...withSettings({ ...LEVEL_SCENES_WITH_SETTINGS, ...LIT_SCENES_WITH_SETTINGS, ...ALONE_SCENES }) };

for (const name of only.length ? only : Object.keys(RUNS)) {
  console.log(name);
  await (RUNS[name] ?? (() => Promise.reject(new Error('no such scene'))))()
    .catch((error) => checks.check(`${name} came to its end`, false, error.stack));
}
checks.exit();
