// The memory tracking of the mock device: GET /api/memory and the hook that makes an allocation fail
// (docs/web-api.md, "Memory"). Apps do not open on the mock, so their table is a fixed example.
// It has been on for a day when it starts.
import { DAY_UPTIME_S, sampleDay } from './memory_sample_day.mjs';

const RECENT = 16;
const isCount = (value) => Number.isInteger(value) && value >= 0 && value <= 0xffffffff;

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
    if (!body || !['free', 'largest', 'psram', 'psram_largest', 'fail', 'settle_ms'].some((key) => key in body)) return false;
    if ('free' in body || 'largest' in body) {
      if (!isCount(body.free) || !isCount(body.largest) || body.largest > body.free) return false;
      ram = { free: body.free, largest: body.largest };
    }
    if ('psram' in body || 'psram_largest' in body) {
      const { psram, psram_largest = psram } = body;
      if (!isCount(psram) || !isCount(psram_largest) || psram_largest > psram) return false;
    }
    if ('settle_ms' in body && !isCount(body.settle_ms)) return false;
    if (!('fail' in body)) return true;
    if (!isCount(body.fail?.size) || !isCount(body.fail?.caps)) return false;
    failures.push({ size: body.fail.size, caps: body.fail.caps, function: 'heap_caps_malloc', task: 'sim-task',
      app: openApp(), uptime_ms: uptime(), ...ram });
    if (failures.length > RECENT) failures.shift();
    return true;
  }
  return { report, change };
}
