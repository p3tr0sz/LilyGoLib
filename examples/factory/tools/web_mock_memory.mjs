// The memory tracking of the mock device: GET /api/memory and the hook that makes an allocation fail
// (docs/web-api.md, "Memory"). Apps do not open on the mock, so their table is a fixed example.
// It has been on for a day when it starts.
import { DAY_UPTIME_S, sampleDay } from './memory_sample_day.mjs';

const RECENT = 16;

// As the simulator reads them (web_tool_memory_dev.cpp): a number from 0 to 2^32 - 1, rounded down. null: it is none.
const count = (value) => typeof value === 'number' && value >= 0 && value <= 0xffffffff ? Math.floor(value) : null;

// null: one of them is no number, or more is in one piece than is free.
function figures(freeValue, largestValue) {
  const free = count(freeValue), largest = count(largestValue);
  return free === null || largest === null || largest > free ? null : { free, largest };
}

export function createMockMemory(uptimeMs, openApp) {
  const failures = [];
  const apps = [
    { app: 'BLE Scanner', opens: 3, refusals: 1, failures: 0, counted: 2, last_free: -48, worst_free: -312, last_largest: 0, worst_largest: -1024 },
    { app: 'Timer', opens: 1, refusals: 0, failures: 0, counted: 1, last_free: 0, worst_free: 0, last_largest: 0, worst_largest: 0 },
    { app: 'GNSS', opens: 1, refusals: 0, failures: 0, counted: 0, last_free: 0, worst_free: 0, last_largest: 0, worst_largest: 0 },
    { app: 'Settings', opens: 12, refusals: 0, failures: 0, counted: 9, last_free: 2048, worst_free: 1536, last_largest: 0, worst_largest: 0 },
  ];
  const day = sampleDay();
  // As in the last sample, until a test says otherwise.
  let ram = { free: day.at(-1).free_kb * 1024, largest: day.at(-1).largest_kb * 1024 };

  const uptime = () => uptimeMs() + DAY_UPTIME_S * 1000;

  const report = () => ({
    uptime_s: Math.floor(uptime() / 1000), ...ram, failures, dropped: 0, apps,
    history: { every_s: 60, at_s: day.map((s) => s.at_s), free_kb: day.map((s) => s.free_kb), largest_kb: day.map((s) => s.largest_kb) },
  });

  // false: a field is missing or out of range, and nothing after it was applied.
  function change(body) {
    if (typeof body !== 'object' || body === null) return false;
    if (!['free', 'largest', 'psram', 'psram_largest', 'fail', 'settle_ms'].some((key) => key in body)) return false;
    if ('free' in body || 'largest' in body) {
      const set = figures(body.free, body.largest);
      if (!set) return false;
      ram = set;
    }
    if ('psram' in body || 'psram_largest' in body) {
      const { psram, psram_largest = psram } = body;
      if (!figures(psram, psram_largest)) return false;
    }
    if ('settle_ms' in body && count(body.settle_ms) === null) return false;
    if (!('fail' in body)) return true;
    const size = count(body.fail?.size), caps = count(body.fail?.caps);
    if (size === null || caps === null) return false;
    failures.push({ size, caps, function: 'heap_caps_malloc', task: 'sim-task', app: openApp(), uptime_ms: uptime(), ...ram });
    if (failures.length > RECENT) failures.shift();
    return true;
  }
  return { report, change };
}
