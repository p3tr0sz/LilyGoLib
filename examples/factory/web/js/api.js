// Client for the watch's web API v1 (docs/web-api.md).

export class ApiError extends Error {
  constructor(status, code, message, data) {
    super(message || code || `HTTP ${status}`);
    this.status = status;
    this.code = code;
    this.data = data;
  }
}

const listeners401 = new Set();
export function onUnpaired(fn) { listeners401.add(fn); return () => listeners401.delete(fn); }

async function request(method, path, { json, body, headers = {} } = {}) {
  const opts = { method, headers: { ...headers }, credentials: 'same-origin', cache: 'no-store' };
  if (json !== undefined) { opts.headers['content-type'] = 'application/json'; opts.body = JSON.stringify(json); }
  else if (body !== undefined) opts.body = body;
  let r;
  try { r = await fetch(path, opts); }
  catch { throw new ApiError(0, 'offline', 'The watch is not answering'); }
  const text = await r.text();
  let data = null;
  try { data = text ? JSON.parse(text) : null; } catch { data = text; }
  if (!r.ok) {
    const code = (data && data.error) || `http_${r.status}`;
    if (r.status === 401 && code === 'unpaired') listeners401.forEach((fn) => fn());
    throw new ApiError(r.status, code, data && data.message, data);
  }
  return data;
}

const q = (p) => encodeURIComponent(p);

export const api = {
  caps: () => request('GET', '/api/caps'),
  device: () => request('GET', '/api/device'),
  auth: () => request('GET', '/api/auth'),
  pair: (pin) => request('POST', '/api/auth/pair', { json: { pin } }),
  logout: (all = false) => request('POST', '/api/auth/logout', { json: { all } }),
  setTime: (epoch, offset_min, tz) => request('POST', '/api/time', { json: { epoch, offset_min, tz } }),
  settings: () => request('GET', '/api/settings'),
  patchSettings: (patch) => request('PATCH', '/api/settings', { json: patch }),
  reboot: () => request('POST', '/api/system/reboot'),
  input: (body) => request('POST', '/api/input', { json: body }),
  display: (body) => request('POST', '/api/display', { json: body }),
  sd: () => request('GET', '/api/sd'),

  // Tools (P4)
  monitor: () => request('GET', '/api/monitor'),
  memory: () => request('GET', '/api/memory'),
  logs: (after = 0) => request('GET', `/api/logs?after=${after}`),
  term: (line, cwd) => request('POST', '/api/term', { json: { line, cwd } }),
  scriptRun: (source, cwd) => request('POST', '/api/script/run', { json: { source, cwd } }),
  scriptList: () => request('GET', '/api/script/list'),
  scriptRead: (name) => request('GET', `/api/script/read?name=${q(name)}`),
  scriptSave: (name, source) => request('POST', '/api/script/save', { json: { name, source } }),
  scriptDelete: (name) => request('POST', '/api/script/delete', { json: { name } }),
  automationList: () => request('GET', '/api/automation/list'),
  automationRead: (id) => request('GET', `/api/automation/read?id=${q(id)}`),
  automationSave: (rule) => request('POST', '/api/automation/save', { json: rule }),
  automationDelete: (id) => request('POST', '/api/automation/delete', { json: { id } }),
  automationTest: (rule, event) => request('POST', '/api/automation/test', { json: { rule, event } }),
  notify: (body) => request('POST', '/api/notify', { json: body }),
  notifications: () => request('GET', '/api/notify'),
  sensors: () => request('GET', '/api/sensors'),
  gnss: () => request('GET', '/api/gnss'),
  loraConfig: () => request('GET', '/api/lora/config'),
  loraPatch: (patch) => request('PATCH', '/api/lora/config', { json: patch }),
  loraSend: (body) => request('POST', '/api/lora/send', { json: body }),
  loraLog: () => request('GET', '/api/lora/log'),
  nfc: () => request('GET', '/api/nfc'),
  nfcScan: (seconds) => request('POST', '/api/nfc/scan', { json: { seconds } }),
  nfcStop: () => request('POST', '/api/nfc/stop'),
  recorder: () => request('GET', '/api/recorder'),
  recStart: (body = {}) => request('POST', '/api/recorder/start', { json: body }),
  recStop: () => request('POST', '/api/recorder/stop'),
  audio: () => request('GET', '/api/audio'),
  audioPlay: (path) => request('POST', '/api/audio/play', { json: { path } }),
  audioStop: () => request('POST', '/api/audio/stop'),
  audioPatch: (patch) => request('PATCH', '/api/audio', { json: patch }),
  wifiScan: () => request('POST', '/api/wifi/scan'),
  wifiResult: () => request('GET', '/api/wifi/scan'),
  bleScan: (seconds) => request('POST', '/api/ble/scan', { json: { seconds } }),
  bleResult: () => request('GET', '/api/ble/scan'),
  // P5
  link: () => request('GET', '/api/link'),
  linkEnable: (on) => request('POST', '/api/link/enable', { json: { on } }),
  linkSend: (path, to_mac) => request('POST', '/api/link/send', { json: { path, to_mac } }),
  linkCancel: () => request('POST', '/api/link/cancel'),
  hid: () => request('GET', '/api/hid'),
  hidType: (text) => request('POST', '/api/hid/type', { json: { text } }),
  hidRun: (body) => request('POST', '/api/hid/run', { json: body }),
  hidStop: () => request('POST', '/api/hid/stop'),
  net: () => request('GET', '/api/net'),
  netResolve: (host) => request('POST', '/api/net/resolve', { json: { host } }),
  netTcp: (host, port) => request('POST', '/api/net/tcp', { json: { host, port } }),
  netChannels: () => request('GET', '/api/net/channels'),
  ota: () => request('GET', '/api/ota'),
  otaCommit: () => request('POST', '/api/ota/commit'),
  otaRollback: () => request('POST', '/api/ota/rollback'),
  // OTA upload streams raw bytes with progress (like file upload).
  otaUpload(blob, onProgress) {
    return new Promise((resolve, reject) => {
      const x = new XMLHttpRequest();
      x.open('POST', '/api/ota/upload');
      x.upload.onprogress = (e) => { if (e.lengthComputable && onProgress) onProgress(e.loaded / e.total); };
      x.onload = () => {
        let data = null; try { data = JSON.parse(x.responseText); } catch {}
        if (x.status >= 200 && x.status < 300) resolve(data);
        else { if (x.status === 401) listeners401.forEach((fn) => fn()); reject(new ApiError(x.status, data && data.error, data && data.message, data)); }
      };
      x.onerror = () => reject(new ApiError(0, 'offline', 'Upload interrupted'));
      x.send(blob);
    });
  },
  writeText: (path, text) => request('PUT', `/api/files/content?path=${q(path)}`, { body: text, headers: { 'content-type': 'application/octet-stream' } }),
  sdMount: () => request('POST', '/api/sd/mount'),
  sdUnmount: () => request('POST', '/api/sd/unmount'),

  list: (path) => request('GET', `/api/files?path=${q(path)}`),
  mkdir: (path) => request('POST', '/api/files/mkdir', { json: { path } }),
  move: (from, to, overwrite = false) => request('POST', '/api/files/move', { json: { from, to, overwrite } }),
  copy: (from, to, overwrite = false) => request('POST', '/api/files/copy', { json: { from, to, overwrite } }),
  remove: (path, recursive = false) => request('DELETE', `/api/files?path=${q(path)}${recursive ? '&recursive=1' : ''}`),
  contentUrl: (path) => `/api/files/content?path=${q(path)}`,
  readText: async (path, max = 1 << 20) => {
    const r = await fetch(`/api/files/content?path=${q(path)}`, { headers: { range: `bytes=0-${max - 1}` }, credentials: 'same-origin' });
    if (r.status === 416) return '';            // empty file
    if (!r.ok) throw new ApiError(r.status, 'read_failed');
    return r.text();
  },

  // Generic helpers for custom tool endpoints (P9 NucleoOS parity)
  get: (path) => request('GET', path),
  post: (path, body) => request('POST', path, { json: body }),
  patch: (path, body) => request('PATCH', path, { json: body }),
  del: (path) => request('DELETE', path),

  // P9 NucleoOS parity tool APIs
  sniffer: () => request('GET', '/api/sniffer'),
  snifferStart: (opts) => request('POST', '/api/sniffer/start', { json: opts }),
  snifferStop: () => request('POST', '/api/sniffer/stop'),
  airspace: () => request('GET', '/api/airspace'),
  airspaceStart: () => request('POST', '/api/airspace/start'),
  airspaceStop: () => request('POST', '/api/airspace/stop'),
  sentinel: () => request('GET', '/api/sentinel'),
  sentinelStart: () => request('POST', '/api/sentinel/start'),
  sentinelStop: () => request('POST', '/api/sentinel/stop'),
  presence: () => request('GET', '/api/presence'),
  presenceStart: () => request('POST', '/api/presence/start'),
  presenceStop: () => request('POST', '/api/presence/stop'),
  presenceCsiStart: (threshold = 0.35) => request('POST', '/api/presence/csi/start', { json: { threshold } }),
  presenceCsiStop: () => request('POST', '/api/presence/csi/stop'),
  presenceCsiCalibrate: (zone = 'all') => request('POST', '/api/presence/csi/calibrate', { json: { zone } }),
  presenceFaroStart: (channel) => request('POST', '/api/presence/faro/start', { json: channel ? { channel } : {} }),
  presenceFaroStop: () => request('POST', '/api/presence/faro/stop'),
  presenceAlarmArm: (exit_s = 10, duration_s = 30) => request('POST', '/api/presence/alarm/arm', { json: { exit_s, duration_s } }),
  presenceAlarmDisarm: () => request('POST', '/api/presence/alarm/disarm'),
  fido2: () => request('GET', '/api/fido2'),
  fido2Register: (rp, user) => request('POST', '/api/fido2/register', { json: { rp, user } }),
  fido2Authenticate: (rp) => request('POST', '/api/fido2/authenticate', { json: { rp } }),
  fido2Credentials: () => request('GET', '/api/fido2/credentials'),
  fido2Remove: (index) => request('POST', '/api/fido2/remove', { json: { index } }),
  evilportal: () => request('GET', '/api/evilportal'),
  evilportalStart: (ssid, templateId = 0, gateway = '') => request('POST', '/api/evilportal/start', { json: { ssid, templateId, gateway, authorized: true } }),
  evilportalStartTwin: (ssid, bssid, channel, coherent, templateId = 0, gateway = '', psk = '') => request('POST', '/api/evilportal/start-twin', { json: { ssid, bssid, channel, coherent, templateId, gateway, psk, authorized: true } }),
  evilportalStartKarma: (templateId = 0, gateway = '', ssid = '') => request('POST', '/api/evilportal/start-karma', { json: { templateId, gateway, ssid, authorized: true } }),
  evilportalReloadTemplates: () => request('POST', '/api/evilportal/templates/reload', { json: {} }),
  evilportalStop: () => request('POST', '/api/evilportal/stop'),
  evilportalCaptures: () => request('GET', '/api/evilportal/captures'),
  evilportalClear: () => request('POST', '/api/evilportal/clear'),
  evilportalSettings: (settings) => request('PUT', '/api/evilportal/settings', { json: settings }),
  evilportalKarmaScan: (seconds = 30) => request('POST', '/api/evilportal/karma-scan', { json: { seconds, authorized: true } }),
  evilportalKarma: () => request('GET', '/api/evilportal/karma'),
  evilportalClone: (ssid) => request('POST', '/api/evilportal/clone', { json: { ssid, authorized: true } }),
  deauthflood: () => request('GET', '/api/deauthflood'),
  deauthfloodStart: (opts) => request('POST', '/api/deauthflood/start', { json: opts }),
  deauthfloodCampaignStart: (opts) => request('POST', '/api/deauthflood/campaign/start', { json: opts }),
  deauthfloodStop: () => request('POST', '/api/deauthflood/stop'),
  deauthfloodScan: () => request('POST', '/api/deauthflood/scan'),
  deauthfloodTargets: () => request('GET', '/api/deauthflood/targets'),
  beaconspam: () => request('GET', '/api/beaconspam'),
  beaconspamStart: (opts) => request('POST', '/api/beaconspam/start', { json: opts }),
  beaconspamCampaignStart: (opts) => request('POST', '/api/beaconspam/campaign/start', { json: opts }),
  beaconspamStop: () => request('POST', '/api/beaconspam/stop'),
  beaconspamSetSsids: (ssids) => request('PUT', '/api/beaconspam/ssids', { json: ssids }),

  // Upload with progress (fetch has no upload progress). Resolves with {ok, size}.
  write(path, blob, onProgress) {
    return new Promise((resolve, reject) => {
      const x = new XMLHttpRequest();
      x.open('PUT', `/api/files/content?path=${q(path)}`);
      x.upload.onprogress = (e) => { if (e.lengthComputable && onProgress) onProgress(e.loaded / e.total); };
      x.onload = () => {
        let data = null; try { data = JSON.parse(x.responseText); } catch {}
        if (x.status >= 200 && x.status < 300) resolve(data);
        else {
          if (x.status === 401) listeners401.forEach((fn) => fn());
          reject(new ApiError(x.status, data && data.error, data && data.message, data));
        }
      };
      x.onerror = () => reject(new ApiError(0, 'offline', 'Upload interrupted'));
      x.send(blob);
    });
  },
};

// ---------------------------------------------------------------- events

// Said just before the watch drops the connection while an app is open (docs/web-api.md, Events).
const PAUSING = ['system.wifi.pausing', 'system.desktop.pausing'];
// The app may close at any moment, and a watch that is off the network answers nothing at all: a browser would wait
// for a minute or more. So a try gets 2 s, and the next one comes 2 s later at most.
const PAUSED_TRY_MS = 2000, PAUSED_WAIT_MS = 2000;

// One event socket for the whole desktop. Reconnects with backoff, except after seat.lost
// (another desktop took over) until reconnect() is called.
export const events = (() => {
  const topics = new Map();
  const state = new Set();
  let ws = null, retry = 0, timer = null, tryTimer = null, seatLost = false, isPaused = false, wanted = false, status = 'closed';

  const setStatus = (s) => { status = s; state.forEach((fn) => fn(s)); };
  const emit = (t, d) => {
    (topics.get(t) || []).forEach((fn) => { try { fn(d); } catch (e) { console.error(e); } });
    (topics.get('*') || []).forEach((fn) => { try { fn(d, t); } catch (e) { console.error(e); } });
  };

  function open() {
    clearTimeout(timer);
    if (!wanted || seatLost) return;
    const url = `${location.protocol === 'https:' ? 'wss' : 'ws'}://${location.host}/api/events`;
    try { ws = new WebSocket(url); } catch { schedule(); return; }
    const socket = ws;
    setStatus('connecting');
    if (isPaused) tryTimer = setTimeout(leave, PAUSED_TRY_MS);
    ws.onopen = () => { retry = 0; clearTimeout(tryTimer); };
    ws.onmessage = (e) => {
      let m; try { m = JSON.parse(e.data); } catch { return; }
      if (m.t === 'hello') { isPaused = false; setStatus('open'); }
      if (m.t === 'seat.lost') { seatLost = true; setStatus('seat-lost'); }
      emit(m.t, m.d || {});
      if (PAUSING.includes(m.t)) { isPaused = true; leave(); }
    };
    ws.onclose = () => { if (ws === socket) closed(); };       // not when a newer one has taken its place
    ws.onerror = () => {};
  }
  function closed() {
    clearTimeout(tryTimer);
    ws = null;
    if (!seatLost) { setStatus('closed'); schedule(); }
  }
  // Without waiting for the other side, which may be gone.
  function leave() {
    const socket = ws;
    if (!socket) return;
    socket.onopen = socket.onmessage = socket.onclose = null;
    socket.close();
    closed();
  }
  function schedule() {
    if (!wanted || seatLost) return;
    retry = Math.min(retry + 1, 6);
    timer = setTimeout(open, Math.min(500 * 2 ** retry, isPaused ? PAUSED_WAIT_MS : Infinity));
  }
  return {
    start() { wanted = true; if (!ws) open(); },
    stop() { wanted = false; clearTimeout(timer); if (ws) ws.close(); ws = null; setStatus('closed'); },
    reconnect() { seatLost = false; retry = 0; if (ws) ws.close(); ws = null; open(); },
    on(topic, fn) {
      if (!topics.has(topic)) topics.set(topic, new Set());
      topics.get(topic).add(fn);
      return () => topics.get(topic).delete(fn);
    },
    onStatus(fn) { state.add(fn); fn(status); return () => state.delete(fn); },
    get status() { return status; },
  };
})();
