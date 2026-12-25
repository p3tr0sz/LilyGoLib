// For unit tests: a clock like realClock of patient_request.mjs that only moves when somebody waits.
export function fakeClock() {
  let ms = 0;
  return { now: () => ms, pause: async (wait) => { ms += wait; } };
}
