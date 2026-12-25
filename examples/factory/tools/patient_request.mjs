// Asking a watch that is busy or away for a while (watch_client.mjs): the UI thread answers 503 while an app is
// opening, and there is no network at all while a Bluetooth app is open.
//
// An error with a `status` is an answer of the watch; one without is no answer.
export const isBusyOrAway = (error) => error.status === undefined || error.status === 503;

export const realClock = { now: () => Date.now(), pause: (ms) => new Promise((done) => setTimeout(done, ms)) };

// Does `request` again while the watch is busy or away. Any other error is thrown, and so is the last one once
// `limitMs()` has passed: it is asked each time, because an answer in between may change it. `onWait` hears of
// every wait before it begins, with the error and the time gone by.
export async function patiently(request, { everyMs, limitMs, onWait = () => {}, clock = realClock }) {
  const start = clock.now();
  for (;;) {
    try { return await request(); } catch (error) {
      const waited = clock.now() - start;
      if (!isBusyOrAway(error) || waited >= limitMs()) throw error;
      onWait(error, waited);
    }
    await clock.pause(everyMs);
  }
}
