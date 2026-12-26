// The mock device's scans for the desktop (docs/web-api.md, Scanners), one for Wi-Fi and one for Bluetooth: one at a time,
// which ends after a second at most. A test says with POST /api/_dev/wifi-scan or /api/_dev/ble-scan how the next one ends.
const OUTCOMES = ['complete', 'stopped', 'failed'];
const nowEpoch = () => Math.floor(Date.now() / 1000);
const wobble = (rssi) => rssi + Math.round(Math.random() * 4 - 2);

const wifiNetwork = ([ssid, bssid, rssi, channel, auth]) => ({ ssid, bssid, rssi: wobble(rssi), channel, auth });
const bleDevice = ([name, addr, rssi, connectable, mfr, services]) => ({ addr, name, rssi: wobble(rssi), connectable, mfr, services });

// The channel overview of Net Tools scans with the same radio: how a test wants the next scan to end holds for whichever is next.
export function createMockWifiScan(nearby, publish) {
  const radio = { next: null };
  const hear = () => nearby.map(wifiNetwork);
  const scan = createMockScan('wifi.scan', 'networks', hear, publish, radio);
  return { ...scan, channels: createMockChannels(createMockScan(null, 'networks', hear, () => {}, radio), radio) };
}
export const createMockBleScan = (nearby, publish) => createMockScan('ble.scan', 'devices', () => nearby.map(bleDevice), publish, { next: null });

// GET /api/net/channels: starts a scan when the last one is old, and answers at once with what the last complete one found.
function createMockChannels(scan, radio) {
  const OLD_MS = 20000;
  let asked = 0;
  return () => {
    if (radio.next || Date.now() - asked > OLD_MS) { if (scan.start()) asked = Date.now(); }
    const { scanning, outcome, networks } = scan.result();
    const aps = networks.filter((ap) => ap.channel <= 14).map(({ ssid, bssid, channel, rssi }) => ({ ssid, bssid, channel, rssi }));
    const channels = Array.from({ length: 13 }, (_, i) => ({
      channel: i + 1,
      count: aps.filter((ap) => ap.channel === i + 1).length,
      score: aps.reduce((sum, ap) => sum + Math.max(0, 5 - Math.abs(ap.channel - i - 1)), 0),
    }));
    const best = channels.reduce((b, c) => (c.score < b.score ? c : b)).channel;
    return { best, scanning, outcome, channels, aps };
  };
}

function createMockScan(topic, list, hear, publish, radio) {
  let state = { scanning: false, outcome: null, ts: null, [list]: [] };

  const heard = () => hear().sort((x, y) => y.rssi - x.rssi);

  function end() {
    const { outcome = 'complete', empty = false } = radio.next ?? {};
    radio.next = null;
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
    radio.next = { outcome, empty };
    return true;
  }

  return { start, endNextWith, result: () => state };
}
