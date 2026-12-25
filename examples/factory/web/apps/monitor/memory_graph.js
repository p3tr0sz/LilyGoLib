// The history of internal RAM as the columns a graph can show. The watch does the same in
// apps/monitor/application/memory_graph.cpp, with as many columns, because how far back the graph and its lowest
// figures reach depends on them; apps/monitor/tests/memory_page_cases.tsv holds both to it.
//
// Each column keeps the lowest figures of its time, because the low points are what matters. The time axis is as
// short as the history allows.

const COLUMNS = 120;
const HOURS = [1, 3, 6, 12, 24];
const TOPS = [32, 64, 96, 128, 192, 256, 384, 512];

const topFor = (highest) => TOPS.find((top) => highest <= top) ?? Math.ceil(highest / 256) * 256;

const lower = (column, free, largest) => (column
  ? { free: Math.min(column.free, free), largest: Math.min(column.largest, largest) }
  : { free, largest });

// memory: the answer of GET /api/memory. Its reading of this moment ends the graph: the last sample can be a minute
// old, and the graph must not end at other figures than those shown beside it. Without a history there is no graph.
// columns: {free, largest} in KB, oldest first, or null where the watch slept or was off.
export function memoryGraph(memory) {
  const { uptime_s: uptimeS, history } = memory;
  const { every_s: every, at_s: at, free_kb: free, largest_kb: largest } = history;
  const firstOf = (hours) => Math.floor(uptimeS / (hours * 3600 / COLUMNS)) + 1 - COLUMNS;
  const isShown = (atS, hours) => Math.floor(atS / (hours * 3600 / COLUMNS)) >= firstOf(hours);
  const hours = at.length ? HOURS.find((h) => isShown(at[0], h)) ?? HOURS.at(-1) : HOURS[0];
  const seconds = hours * 3600 / COLUMNS, first = firstOf(hours);
  const columns = Array(COLUMNS).fill(null);
  let lowest = null, highest = 0;
  const add = (atS, end, freeKb, largestKb) => {
    const from = Math.max(Math.floor(atS / seconds) - first, 0);
    const to = Math.min(Math.floor((end - 1) / seconds) - first, COLUMNS - 1);
    if (from > to) return;
    for (let column = from; column <= to; column++) columns[column] = lower(columns[column], freeKb, largestKb);
    lowest = lower(lowest, freeKb, largestKb);
    highest = Math.max(highest, freeKb);
  };
  at.forEach((atS, i) => {
    // A sample holds until the next one, or for its own minute when the watch slept after it.
    const next = at[i + 1] ?? uptimeS;
    add(atS, Math.max(next - atS <= 2 * every ? next : atS + every, atS + 1), free[i], largest[i]);
  });
  if (at.length) add(uptimeS, uptimeS + 1, Math.floor(memory.free / 1024), Math.floor(memory.largest / 1024));
  return { hours, seconds, top: topFor(highest), lowest, columns };
}

// How long ago the middle of a column was, in seconds.
export const columnAge = (graph, column) => Math.round((graph.columns.length - column - 0.5) * graph.seconds);
