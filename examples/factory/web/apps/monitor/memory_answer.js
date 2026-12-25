// Whether an answer of GET /api/memory has everything the panel shows. One that was cut off on its way does not.

const isNumber = Number.isFinite;

function isHistory(history) {
  const columns = [history?.at_s, history?.free_kb, history?.largest_kb];
  return isNumber(history?.every_s)
    && columns.every((column) => Array.isArray(column) && column.length === columns[0].length && column.every(isNumber));
}

const isWhole = (memory) => [memory?.uptime_s, memory?.free, memory?.largest].every(isNumber)
  && Array.isArray(memory.failures) && Array.isArray(memory.apps) && isHistory(memory.history);

// The same answer, or an error with a message for the user.
export function wholeAnswer(memory) {
  if (!isWhole(memory)) throw new Error('The answer of the watch is not complete.');
  return memory;
}
