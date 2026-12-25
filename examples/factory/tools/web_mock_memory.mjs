// The memory tracking of the mock device: GET /api/memory and the hook that makes an allocation fail
// (docs/web-api.md, "Memory"). Apps do not open on the mock, so their table is a fixed example.
const RECENT = 16;
// The mock has been on for 8 hours and 3 minutes when it starts, and slept for 8 hours of them.
const NIGHT_S = 8 * 3600;
const AWAKE_S = 180;
const isCount = (value) => Number.isInteger(value) && value >= 0 && value <= 0xffffffff;

export function createMockMemory(uptimeMs, openApp) {
  let ram = { free: 40960, largest: 20480 };
  const failures = [];
  const apps = [
    { app: 'BLE Scanner', opens: 3, refusals: 1, failures: 0, counted: 2, last_free: -48, worst_free: -312, last_largest: 0, worst_largest: -1024 },
    { app: 'Timer', opens: 1, refusals: 0, failures: 0, counted: 1, last_free: 0, worst_free: 0, last_largest: 0, worst_largest: 0 },
  ];

  const uptime = () => uptimeMs() + (NIGHT_S + AWAKE_S) * 1000;

  const report = () => ({
    uptime_s: Math.floor(uptime() / 1000), ...ram, failures, dropped: 0, apps,
    history: { every_s: 60, at_s: [0, 60, 60 + NIGHT_S, 120 + NIGHT_S], free_kb: [55, 57, 40, 41], largest_kb: [43, 45, 20, 21] },
  });

  // false: a field is missing or out of range, and nothing after it was applied.
  function change(body) {
    if (!body || !['free', 'largest', 'psram', 'fail', 'settle_ms'].some((key) => key in body)) return false;
    if ('free' in body || 'largest' in body) {
      if (!isCount(body.free) || !isCount(body.largest) || body.largest > body.free) return false;
      ram = { free: body.free, largest: body.largest };
    }
    if ('psram' in body && !isCount(body.psram)) return false;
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
