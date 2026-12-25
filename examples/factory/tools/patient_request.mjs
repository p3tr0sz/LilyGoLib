// Asking a watch that is busy or away for a while (soak_test.mjs): the UI thread answers 503 while an app is
// opening, and there is no network at all while a Bluetooth app is open.
//
// An error with a `status` is an answer of the watch; one without is no answer.
export const isBusy = (error) => error.status === 503;
export const isBusyOrAway = (error) => error.status === undefined || isBusy(error);

export const realClock = { now: () => Date.now(), pause: (ms) => new Promise((done) => setTimeout(done, ms)) };

// Does `request` again while its error `mayPass`, for at most `limitMs`; then, or at any other error, throws it.
export async function patiently(request, { mayPass, everyMs, limitMs, clock = realClock }) {
  const until = clock.now() + limitMs;
  for (;;) {
    try { return await request(); } catch (error) {
      if (!mayPass(error) || clock.now() >= until) throw error;
    }
    await clock.pause(everyMs);
  }
}
