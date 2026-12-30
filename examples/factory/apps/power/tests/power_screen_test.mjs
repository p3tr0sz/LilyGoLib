#!/usr/bin/env node
// Power and the power menu on the simulator of the watch: only a hold lets it sleep, and while a file comes in or the desktop
// records, the watch asks before it goes off, restarts or sleeps. The simulator counts what it would have done.
//
//   node apps/power/tests/power_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
// Not in run_checks.sh: needs a simulator.
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { slowUpload } from '../../../tools/slow_upload.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SIM = { program, port, pictures };
const OPENS_MS = 1500, ENDS_MS = 2000, FINISHED_MS = 4000;
const TOAST_GONE_MS = 2500;
const RECORDING = { path: '/sd/long.wav', max_s: 60 };

const APP = { name: 'Power', open: (watch) => watch.launch('Power'), off: [200, 110], sleep: [200, 210], restart: [200, 310] };
const MENU = {
  name: 'Power menu', open: (watch) => watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' }),
  off: [250, 121], restart: [250, 209], sleep: [250, 297],
};
const ANYWAY = [250, 267], CANCEL = [250, 348];        // of the question

const checks = new Checks();

class LeavingWatch {
  constructor(watch) { this.watch = watch; }

  async ends() {
    const { shutdowns, sleeps, restarts } = await (await this.watch.call('GET', '/api/_dev/battery')).json();
    return `off ${shutdowns}, sleep ${sleeps}, restart ${restarts}`;
  }
  async expectEnds(name, expected) {
    const ends = await this.ends();
    checks.check(`${name}: ${expected}`, ends === expected, ends);
  }
  // Nothing else keeps the display lit here.
  async expectAsks(name, isAsking) {
    const { may_go_dark } = await (await this.watch.call('GET', '/api/_dev/display')).json();
    checks.check(`${name}: ${isAsking ? 'it asks' : 'it does not ask'}`, may_go_dark === !isAsking, `may_go_dark ${may_go_dark}`);
  }
  async open(from) {
    await from.open(this.watch);
    await sleep(OPENS_MS);
  }
  async hold(place) {
    await this.watch.hold(...place);
    await sleep(ENDS_MS);
  }
  async tap(place) {
    await this.watch.tap(...place);
    await sleep(ENDS_MS);
  }
  record = () => this.watch.call('POST', '/api/recorder/start', RECORDING);
  isRecording = async () => (await (await this.watch.call('GET', '/api/recorder')).json()).state === 'recording';
}

const scene = (work) => withFreshWatch(SIM, (watch) => work(new LeavingWatch(watch), watch));

for (const from of [APP, MENU]) {
  await scene(async (leaving, watch) => {
    await leaving.open(from);
    const before = await watch.picture(`${from.name}`);
    await leaving.tap(from.sleep);
    await sleep(TOAST_GONE_MS);
    await leaving.expectEnds(`${from.name}, a tap on Sleep`, 'off 0, sleep 0, restart 0');
    checks.check(`${from.name}, a tap on Sleep: the page is as before`, looksLike(await watch.picture(`${from.name} after a tap`), before), 'another');
    if (from === APP) {                                 // too short to go back
      for (const length of [20, 45, 77]) await watch.swipe(33, from.sleep[1], 33 + length, from.sleep[1]);
      await sleep(TOAST_GONE_MS);
      await leaving.expectEnds(`${from.name}, short swipes over Sleep`, 'off 0, sleep 0, restart 0');
    }
    await leaving.hold(from.sleep);
    await leaving.expectEnds(`${from.name}, a hold on Sleep`, 'off 0, sleep 1, restart 0');
  });

  await scene(async (leaving, watch) => {
    await leaving.record();
    await leaving.open(from);
    await leaving.hold(from.off);
    await watch.picture(`${from.name} asks`);
    await leaving.expectAsks(`${from.name} while the desktop records`, true);
    await leaving.tap(CANCEL);
    await leaving.expectAsks(`${from.name}, Cancel`, false);
    await leaving.expectEnds(`${from.name}, Cancel`, 'off 0, sleep 0, restart 0');
    checks.check(`${from.name}, Cancel: the recording goes on`, await leaving.isRecording(), 'it has ended');
    if (from === MENU) await leaving.open(from);
    await leaving.hold(from.off);
    await leaving.tap(ANYWAY);
    await leaving.expectEnds(`${from.name}, Power off anyway`, 'off 1, sleep 0, restart 0');
  });

  await scene(async (leaving, watch) => {
    const upload = slowUpload(watch);
    await leaving.open(from);
    await leaving.hold(from.restart);
    await leaving.expectAsks(`${from.name} while a file comes in`, true);
    const asks = await watch.picture(`${from.name} asks about a file`);
    checks.check(`${from.name}: the file arrives under the question`, (await upload.finish()) < 300, 'it did not');
    await sleep(FINISHED_MS);
    await leaving.expectAsks(`${from.name}, the file is there`, true);
    checks.check(`${from.name}, the file is there: it says so`, !looksLike(await watch.picture(`${from.name} has finished`), asks), 'the same text');
    await leaving.expectEnds(`${from.name}, the file is there`, 'off 0, sleep 0, restart 0');
    await leaving.tap(ANYWAY);
    await leaving.expectEnds(`${from.name}, Restart anyway`, 'off 0, sleep 0, restart 1');
  });
}

await scene(async (leaving, watch) => {
  await leaving.record();
  await leaving.open(APP);
  await leaving.hold(APP.sleep);
  const asks = await watch.picture('Sleep asks');
  await watch.call('POST', '/api/_dev/close', {});
  await sleep(OPENS_MS);
  checks.check('Power closed under the question: the question stays', looksLike(await watch.picture('Sleep asks, closed'), asks), 'another screen');
  checks.check('Power closed under the question: no app is open', (await watch.openApp()) === '', 'one is');
  await leaving.tap(ANYWAY);
  await leaving.expectEnds('Power closed under the question, Sleep anyway', 'off 0, sleep 1, restart 0');
  watch.mustRun();
});
checks.exit();
