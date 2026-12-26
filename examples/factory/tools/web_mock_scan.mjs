// The mock device's Bluetooth scan for the desktop (docs/web-api.md, Scanners): one at a time, which ends after a second at
// most. A test says with POST /api/_dev/ble-scan how the next one ends.
const OUTCOMES = ['complete', 'stopped', 'failed'];
const nowEpoch = () => Math.floor(Date.now() / 1000);
const wobble = (rssi) => rssi + Math.round(Math.random() * 4 - 2);

export function createMockBleScan(nearby, publish) {
  let state = { scanning: false, outcome: null, ts: null, devices: [] };
  let next = {};

  const heard = () => nearby.map(([name, addr, rssi, connectable, mfr, services]) => ({ addr, name, rssi: wobble(rssi), connectable, mfr, services }))
    .sort((x, y) => y.rssi - x.rssi);

  function end() {
    const { outcome = 'complete', empty = false } = next;
    next = {};
    if (outcome === 'complete') state = { scanning: false, outcome, ts: nowEpoch(), devices: empty ? [] : heard() };
    else state = { ...state, scanning: false, outcome };        // the last result stays
    publish('ble.scan', state);
  }

  // false: one is running, and the request joins it.
  function start(seconds) {
    if (state.scanning) return false;
    state = { ...state, scanning: true };
    setTimeout(end, Math.min(seconds * 1000, 1000));
    return true;
  }

  // false: a field is wrong.
  function endNextWith(body) {
    const { outcome, empty = false } = body ?? {};
    if (!OUTCOMES.includes(outcome) || typeof empty !== 'boolean') return false;
    next = { outcome, empty };
    return true;
  }

  return { start, endNextWith, result: () => state };
}
