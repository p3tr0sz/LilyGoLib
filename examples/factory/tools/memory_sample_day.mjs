// A made-up day of a watch for tests and for the mock device: worn for some hours, asleep at night, short of memory
// while Bluetooth runs, and in the middle of it one minute with hardly any memory left.
const MINUTE = 60, HOUR = 60 * MINUTE;
const AWAKE_BEFORE_S = 13 * HOUR, NIGHT_S = 7 * HOUR, AWAKE_AFTER_S = 5 * HOUR;
const LOW_MINUTE_AT_S = 9 * HOUR;

export const DAY_UPTIME_S = AWAKE_BEFORE_S + NIGHT_S + AWAKE_AFTER_S;

const bluetoothRuns = (at) => (at > 3 * HOUR && at < 5 * HOUR) || (at > 22 * HOUR && at < 23.5 * HOUR);
const wave = (at) => Math.round(3 * Math.sin(at / 1700) + 2 * Math.sin(at / 410));

function ramAt(at) {
  if (at === LOW_MINUTE_AT_S) return { free_kb: 21, largest_kb: 9 };
  const free_kb = (bluetoothRuns(at) ? 57 : 91) + wave(at);
  return { free_kb, largest_kb: bluetoothRuns(at) ? free_kb - 12 : free_kb - 14 - (at > 20 * HOUR ? 6 : 0) };
}

// [{at_s, free_kb, largest_kb}], oldest first, up to DAY_UPTIME_S.
export function sampleDay() {
  const samples = [];
  for (let at_s = 0; at_s <= DAY_UPTIME_S; at_s += MINUTE) {
    const asleep = at_s > AWAKE_BEFORE_S && at_s < AWAKE_BEFORE_S + NIGHT_S;
    if (!asleep) samples.push({ at_s, ...ramAt(at_s) });
  }
  return samples;
}
