// One soak run on a watch (docs/web-api.md, "/api/_dev/soak"), as soak_test.mjs follows it: start it or take up
// the one that is going on, wait for its end, and judge what the apps left behind.
import { realClock } from './patient_request.mjs';

const LOOK_EVERY_MS = 3000;
const ENDED = ['done', 'stuck', 'stopped', 'idle'];
const together = (apps) => [...apps].sort().join(', ');
// An older build does not say how long it waits.
const compared = ({ settle_ms }) => (settle_ms === undefined ? '' : `, memory compared ${settle_ms / 1000} s after each close`);

// A run going on for the same apps is taken up: the answer to an earlier start may not have arrived, or the
// script was stopped and started again.
export async function startOrRejoin(watch, plan, say = console.log) {
  try {
    const started = await watch.post('/api/_dev/soak', plan);
    say(`${plan.apps.length} apps, ${plan.times} times each${compared(started)}`);
  } catch (error) {
    if (error.status !== 409) throw error;
    const run = await watch.get('/api/_dev/soak');
    const { plan: going = [], times } = run;
    if (together(going) !== together(plan.apps)) {
      throw new Error(`a run for other apps is going on (${together(going)}): wait for it, or end it with --stop`);
    }
    say(`rejoined the run going on: ${going.length} apps, ${times} times each${compared(run)}`);
  }
}

// Until the run has ended; returns its last state, with the results of its rounds.
export async function follow(watch, { say = console.log, clock = realClock } = {}) {
  let shown = '';
  for (;;) {
    const soak = await watch.get('/api/_dev/soak');
    if (soak.app !== shown) say(`  ${Math.min(soak.apps_done + 1, soak.apps)}/${soak.apps}  ${shown = soak.app}`);
    if (ENDED.includes(soak.state)) return soak;
    await clock.pause(LOOK_EVERY_MS);
  }
}

// The run started last, whoever started it; followed to its end if it is going on. Only the first look can say that
// there is none: idle after that is a watch that restarted during the run.
export async function lastRun(watch, how) {
  const soak = await watch.get('/api/_dev/soak');
  if (soak.state === 'idle') throw new Error('no run to show: none was started since the watch started');
  return ENDED.includes(soak.state) ? soak : follow(watch, how);
}

// What the run showed, in lines to print, and whether it is good. An app that was never counted is told, but is no
// failure: it may not fit, or its close was not the last thing going on.
export function verdict({ state, app, plan = [], results }, threshold) {
  // idle at the end means the watch restarted: the results are gone with it.
  if (state === 'idle') return { lines: ['the run did not finish: the watch restarted'], good: false };
  if (!results) return { lines: ['cannot judge the run: the build on the watch is too old, it gives no results'], good: false };
  const over = results.filter((a) => a.counted && a.worst_free < -threshold);
  const uncounted = plan.filter((name) => !results.some((a) => a.app === name && a.counted));
  const lines = over.map((a) => `OVER ${threshold} bytes: ${a.app} left ${-a.worst_free}`);
  if (uncounted.length) lines.unshift(`never counted (refused, or interrupted): ${uncounted.join(', ')}`);
  if (state !== 'done') lines.push(`the run did not finish: ${state} at ${app}`);
  return { lines, good: state === 'done' && !over.length };
}
