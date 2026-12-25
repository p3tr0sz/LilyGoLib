// The history of internal RAM as the columns a graph can show. The watch does the same in
// apps/monitor/application/memory_graph.cpp; apps/monitor/tests/memory_page_cases.tsv holds both to it.
//
// Each column keeps the lowest figures of its time, because the low points are what matters. The time axis is as
// short as the history allows.

const HOURS = [1, 3, 6, 12, 24];
const TOPS = [32, 64, 96, 128, 192, 256, 384, 512];

const topFor = (highest) => TOPS.find((top) => highest <= top) ?? Math.ceil(highest / 256) * 256;

const lower = (column, free, largest) => (column
  ? { free: Math.min(column.free, free), largest: Math.min(column.largest, largest) }
  : { free, largest });

// history: {every_s, at_s, free_kb, largest_kb} of GET /api/memory; count: a divisor of 3600, for whole seconds in
// each column. columns: {free, largest} in KB, oldest first, or null where the watch slept or was off.
export function memoryGraph(history, uptimeS, count = 240) {
  const { every_s: every, at_s: at, free_kb: free, largest_kb: largest } = history;
  const firstOf = (hours) => Math.floor(uptimeS / (hours * 3600 / count)) + 1 - count;
  const isShown = (atS, hours) => Math.floor(atS / (hours * 3600 / count)) >= firstOf(hours);
  const hours = at.length ? HOURS.find((h) => isShown(at[0], h)) ?? HOURS.at(-1) : HOURS[0];
  const seconds = hours * 3600 / count, first = firstOf(hours);
  const columns = Array(count).fill(null);
  let lowest = null, highest = 0;
  at.forEach((atS, i) => {
    // A sample holds until the next one, or for its own minute when the watch slept after it.
    const next = i + 1 < at.length ? at[i + 1] : uptimeS + 1;
    const end = Math.max(next - atS <= 2 * every ? next : atS + every, atS + 1);
    const from = Math.max(Math.floor(atS / seconds) - first, 0);
    const to = Math.min(Math.floor((end - 1) / seconds) - first, count - 1);
    if (from > to) return;
    for (let column = from; column <= to; column++) columns[column] = lower(columns[column], free[i], largest[i]);
    lowest = lower(lowest, free[i], largest[i]);
    highest = Math.max(highest, free[i]);
  });
  return { hours, seconds, top: topFor(highest), lowest, columns };
}

// How long ago the middle of a column was, in seconds.
export const columnAge = (graph, column) => Math.round((graph.columns.length - column - 0.5) * graph.seconds);
