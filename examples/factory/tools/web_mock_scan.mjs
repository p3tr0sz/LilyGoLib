// The mock device's scans for the desktop (docs/web-api.md, Scanners), one for Wi-Fi and one for Bluetooth: one at a time,
// which ends after a second at most. A test says with POST /api/_dev/wifi-scan or /api/_dev/ble-scan how the next one ends.
const OUTCOMES = ['complete', 'stopped', 'failed'];
const nowEpoch = () => Math.floor(Date.now() / 1000);
const wobble = (rssi) => rssi + Math.round(Math.random() * 4 - 2);

const wifiNetwork = ([ssid, bssid, rssi, channel, auth]) => ({ ssid, bssid, rssi: wobble(rssi), channel, auth });
const bleDevice = ([name, addr, rssi, connectable, mfr, services]) => ({ addr, name, rssi: wobble(rssi), connectable, mfr, services });

export const createMockWifiScan = (nearby, publish) => createMockScan('wifi.scan', 'networks', () => nearby.map(wifiNetwork), publish);
export const createMockBleScan = (nearby, publish) => createMockScan('ble.scan', 'devices', () => nearby.map(bleDevice), publish);

function createMockScan(topic, list, hear, publish) {
  let state = { scanning: false, outcome: null, ts: null, [list]: [] };
  let next = {};

  const heard = () => hear().sort((x, y) => y.rssi - x.rssi);

  function end() {
    const { outcome = 'complete', empty = false } = next;
    next = {};
    if (outcome === 'complete') state = { scanning: false, outcome, ts: nowEpoch(), [list]: empty ? [] : heard() };
    else state = { ...state, scanning: false, outcome };        // the last result stays
    publish(topic, state);
  }

  // false: one is running, and the request joins it.
  function start(seconds = 1) {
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
