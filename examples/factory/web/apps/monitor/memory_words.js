// What the memory part of the Monitor says, and in which order. The watch says the same
// (apps/monitor/application/memory_words.h, worst_first.h); apps/monitor/tests/memory_page_cases.tsv holds both to it.

export const TEXT = {
  free: 'free',
  largest: 'in one piece',
  bluetooth: 'Bluetooth needs 20 KB in one piece',
  graphHelp: 'The fast memory inside the chip, shared by Wi-Fi, Bluetooth and apps. Empty parts: the watch slept or was off.',
  noHistory: 'Nothing recorded yet.',
  failures: 'Requests without memory',
  failuresHelp: 'A part of the watch asked for memory and got none. It often tries another way then, so this is not always a fault.',
  noFailures: 'None since the watch started.',
  apps: 'Apps, after closing',
  appsHelp: 'Free memory shortly after the app closed, compared with before it opened. The worst time counts; minus means less came back.',
  noApps: 'No app opened since the watch started.',
  busy: 'The watch is short of memory just now. Trying again.',
};
export const BLUETOOTH_KB = 20;

const MINUTE = 60, HOUR = 60 * MINUTE, DAY = 24 * HOUR;
const CLOCK_MS = 2 ** 32;                 // uptime_ms starts again after 49 days
const CLOCK_BEHIND_MS = 60 * 1000;        // the report can be a little older than a failure in it

// 1.5 KB, 57 KB: a decimal below 10, unless it is 0; always rounded down.
function inUnit(bytes, unit, name) {
  const tenths = Math.floor(bytes * 10 / unit);
  return `${tenths < 100 ? tenths / 10 : Math.floor(tenths / 10)} ${name}`;
}

export function amount(bytes) {
  if (bytes < 1024) return `${bytes} B`;
  return bytes < 1048576 ? inUnit(bytes, 1024, 'KB') : inUnit(bytes, 1048576, 'MB');
}

export const change = (bytes) => (bytes === 0 ? '0 B' : `${bytes < 0 ? '-' : '+'}${amount(Math.abs(bytes))}`);

export function age(seconds) {
  if (seconds < MINUTE) return 'just now';
  if (seconds < HOUR) return `${Math.floor(seconds / MINUTE)} min ago`;
  if (seconds < DAY) return `${Math.floor(seconds / HOUR)} h ago`;
  const days = Math.floor(seconds / DAY);
  return `${days} ${days === 1 ? 'day' : 'days'} ago`;
}

export const lowest = (graph) => (graph.lowest
  ? `Lowest: ${graph.lowest.free} KB, ${graph.lowest.largest} KB in one piece` : TEXT.noHistory);

export function failureAge(uptimeS, failureUptimeMs) {
  const agoMs = ((uptimeS * 1000 - failureUptimeMs) % CLOCK_MS + CLOCK_MS) % CLOCK_MS;
  return agoMs >= CLOCK_MS - CLOCK_BEHIND_MS ? 0 : Math.floor(agoMs / 1000);
}

// "(none)": not in a task
export const taskName = (failure) => (/^[^(]/.test(failure.task) ? failure.task : '');

export const notRecorded = (dropped) => (dropped ? `${dropped} more ${dropped === 1 ? 'was' : 'were'} not recorded.` : '');

const byName = (a, b) => (a < b ? -1 : a > b ? 1 : 0);

// The app that lost most first, equal ones by name. Apps that were never counted come last: their 0 says nothing.
export const worstFirst = (apps) => [...apps].sort((a, b) => (a.counted === 0) - (b.counted === 0)
  || a.worst_free - b.worst_free || a.worst_largest - b.worst_largest || byName(a.app, b.app));
