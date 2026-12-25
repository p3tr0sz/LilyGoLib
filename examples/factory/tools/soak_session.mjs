// One soak run on a watch (docs/web-api.md, "/api/_dev/soak"), as soak_test.mjs follows it: start it or take up
// the one that is going on, wait for its end, and judge what the apps left behind.
import { realClock } from './patient_request.mjs';

const LOOK_EVERY_MS = 3000;
const ENDED = ['done', 'stuck', 'stopped', 'idle'];
const together = (apps) => [...apps].sort().join(', ');

// A run going on for the same apps is taken up: the answer to an earlier start may not have arrived, or the
// script was stopped and started again.
export async function startOrRejoin(watch, plan, say = console.log) {
  try {
    await watch.post('/api/_dev/soak', plan);
    say(`${plan.apps.length} apps, ${plan.times} times each`);
  } catch (error) {
    if (error.status !== 409) throw error;
    const { plan: going = [], times } = await watch.get('/api/_dev/soak');
    if (together(going) !== together(plan.apps)) {
      throw new Error(`a run for other apps is going on (${together(going)}): wait for it, or end it with --stop`);
    }
    say(`rejoined the run going on: ${going.length} apps, ${times} times each`);
  }
}

// Until the run has ended; returns its last state.
export async function follow(watch, { say = console.log, clock = realClock } = {}) {
  let shown = '';
  for (;;) {
    const soak = await watch.get('/api/_dev/soak');
    if (soak.app !== shown) say(`  ${Math.min(soak.apps_done + 1, soak.apps)}/${soak.apps}  ${shown = soak.app}`);
    if (ENDED.includes(soak.state)) return soak;
    await clock.pause(LOOK_EVERY_MS);
  }
}

// What the run showed, in lines to print, and whether it is good. `rows` are the apps of GET /api/memory. An app
// that was never counted is told, but is no failure: it may not fit, or its close was not the last thing going on.
export function verdict(soak, rows, apps, threshold) {
  const over = rows.filter((a) => a.counted && a.worst_free < -threshold);
  const uncounted = apps.filter((name) => !rows.some((a) => a.app === name && a.counted));
  const lines = over.map((a) => `OVER ${threshold} bytes: ${a.app} left ${-a.worst_free}`);
  if (uncounted.length) lines.unshift(`never counted (refused, or interrupted): ${uncounted.join(', ')}`);
  // idle at the end means the watch restarted: the ledger is gone with it.
  if (soak.state === 'idle') lines.push('the run did not finish: the watch restarted');
  else if (soak.state !== 'done') lines.push(`the run did not finish: ${soak.state} at ${soak.app}`);
  return { lines, good: soak.state === 'done' && !over.length };
}
