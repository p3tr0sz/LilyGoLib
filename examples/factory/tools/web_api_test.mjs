#!/usr/bin/env node
// Checks a server against the web API v1 P1 routes of docs/web-api.md: the mock watch (web_mock_device.mjs)
// or the real watch. Uses its own test folder (/sd/.api-test or /flash/.api-test) and removes it at the end.
//
// Usage:
//   node web_api_test.mjs --url http://localhost:<port> --dev-pin     (mock or simulator: reads the PIN from /api/_dev/pin)
//   node web_api_test.mjs --url http://192.168.1.50 --pin 123456     (watch: PIN from its screen)
//   --root flash   test file routes on the internal flash instead of the SD card
// Needs Node 22+ (global WebSocket). Exit code 1 when a check fails.
// Not in run_checks.sh: needs the mock watch, a simulator or a watch.

import { testAppMemory } from './web_api_test_app_memory.mjs';
import { testMemory } from './web_api_test_memory.mjs';
import { testParts } from './web_api_test_parts.mjs';
import { testPauses } from './web_api_test_pauses.mjs';
import { testQuietApp } from './web_api_test_quiet_app.mjs';
import { testWifiApps } from './web_api_test_wifi_apps.mjs';
import { testServerStop } from './web_api_test_server_stop.mjs';
import { blocksAtRest } from './left_behind.mjs';
import { addressFrom } from './watch_address.mjs';

const args = process.argv.slice(2);
const opt = (n, d) => { const i = args.indexOf(n); return i >= 0 ? args[i + 1] : d; };
const BASE = addressFrom(args);
const ROOT = '/' + opt('--root', 'sd');
const T = `${ROOT}/.api-test`;
let PIN = opt('--pin', '');
let cookie = '';
let passed = 0, failed = 0;

async function call(method, path, body, { raw = false, headers = {} } = {}) {
  const h = { ...headers };
  if (cookie) h.cookie = cookie;
  let b = body;
  if (body !== undefined && !raw) { h['content-type'] = 'application/json'; b = JSON.stringify(body); }
  const r = await fetch(BASE + path, { method, headers: h, body: b, redirect: 'manual' });
  const text = await r.text();
  let json = null; try { json = JSON.parse(text); } catch {}
  return { status: r.status, json, text, headers: r.headers };
}
function check(name, cond, detail) {
  if (cond) { passed++; console.log(`  ok    ${name}`); }
  else { failed++; console.log(`  FAIL  ${name}${detail !== undefined ? `  -> ${typeof detail === 'string' ? detail : JSON.stringify(detail)}` : ''}`); }
}
const q = encodeURIComponent;

// Wait for the server (the simulator takes a few seconds to start).
for (let i = 0; ; i++) {
  try { if ((await fetch(`${BASE}/api/caps`)).ok) break; } catch {}
  if (i >= 60) { console.log(`no server at ${BASE}`); process.exit(2); }
  await new Promise((x) => setTimeout(x, 500));
}
console.log(`web API v1 test: ${BASE}  (files on ${ROOT})`);

// ---- public ----
console.log('public');
let r = await call('GET', '/api/caps');
check('GET /api/caps', r.status === 200 && r.json?.api === 1 && Array.isArray(r.json.caps) && typeof r.json.board === 'string', r.json);
const caps = r.json?.caps || [];
const IS_MOCK = r.json?.fw?.endsWith('web.mock') === true;
for (const c of ['files', 'sd', 'settings', 'time', 'screen', 'input', 'display']) check(`caps has ${c}`, caps.includes(c), caps);
r = await call('GET', '/api/device');
check('GET /api/device unpaired: small view', r.status === 200 && r.json?.battery && !r.json.net && !r.json.mem, r.json);
check('device reports the watch theme', /^#[0-9a-f]{6}$/.test(r.json?.theme?.accent || '') && typeof r.json.theme.name === 'string', r.json?.theme);
r = await call('GET', '/api/auth');
check('GET /api/auth unpaired', r.status === 200 && r.json?.paired === false && r.json.method === 'pin', r.json);
for (const [m, p] of [['GET', '/api/settings'], ['GET', `/api/files?path=${q(ROOT)}`], ['GET', '/api/sd']]) {
  r = await call(m, p);
  check(`${m} ${p.split('?')[0]} needs pairing`, r.status === 401 && r.json?.error === 'unpaired', r.status);
}
// ---- pair (on the watch, Settings > Web desktop must be open: it shows the PIN and opens pairing)
const DEV = args.includes('--dev-pin');
if (!PIN && DEV) PIN = (await call('GET', '/api/_dev/pin')).json?.pin;
if (!PIN) { console.log('no PIN: pass --pin <pin> (from the watch) or --dev-pin (mock, simulator)'); process.exit(2); }
r = await call('POST', '/api/auth/pair', { pin: PIN === '000000' ? '111111' : '000000' });
check('wrong PIN refused', r.status === 401 && r.json?.error === 'bad_pin', r.json);
r = await call('POST', '/api/auth/pair', { pin: PIN });
const setCookie = r.headers.get('set-cookie') || '';
check('POST /api/auth/pair', r.status === 200 && r.json?.ok === true && /session=/.test(setCookie), r.json);
check('session cookie is HttpOnly', /HttpOnly/i.test(setCookie), setCookie);
cookie = setCookie.split(';')[0];

console.log('system');
r = await call('GET', '/api/auth');
check('GET /api/auth paired', r.json?.paired === true, r.json);
r = await call('GET', '/api/device');
check('GET /api/device paired: full view', r.status === 200 && r.json?.net && r.json.time && r.json.mem && r.json.sd, r.json);
const now = Math.floor(Date.now() / 1000);
// The offset of this machine, as the desktop sends it (the simulator's clock follows the host).
const hostOffset = -new Date().getTimezoneOffset();
const hostTz = Intl.DateTimeFormat().resolvedOptions().timeZone;
r = await call('POST', '/api/time', { epoch: now, tz: hostTz, offset_min: hostOffset });
check('POST /api/time', r.status === 200, r.json);
r = await call('GET', '/api/device');
check('time set', Math.abs((r.json?.time?.epoch || 0) - now) <= 5 && r.json.time.synced === true && r.json.time.tz === hostTz && r.json.time.offset_min === hostOffset, r.json?.time);
r = await call('GET', '/api/settings');
const before = r.json;
check('GET /api/settings', r.status === 200 && typeof before?.brightness === 'number', before);
r = await call('PATCH', '/api/settings', { brightness: 42 });
check('PATCH /api/settings', r.status === 200 && Math.abs(r.json?.brightness - 42) <= 1, r.json);
r = await call('PATCH', '/api/settings', { brightness: 'x' });
check('PATCH /api/settings rejects a bad value', r.status === 400, r.status);
r = await call('PATCH', '/api/settings', { brightness: 101 });
check('PATCH /api/settings rejects out of range', r.status === 400, r.status);
// Appearance: colour theme + UI style are readable and writable.
check('GET /api/settings exposes theme + ui_style',
      typeof before?.theme === 'number' && typeof before?.ui_style === 'number', before);
r = await call('PATCH', '/api/settings', { ui_style: 1 });
check('PATCH /api/settings sets ui_style', r.status === 200 && r.json?.ui_style === 1, r.json);
r = await call('PATCH', '/api/settings', { theme: 2 });
check('PATCH /api/settings sets theme', r.status === 200 && r.json?.theme === 2, r.json);
r = await call('PATCH', '/api/settings', { ui_style: 9 });
check('PATCH /api/settings rejects bad ui_style', r.status === 400, r.status);
r = await call('PATCH', '/api/settings', { theme: 99 });
check('PATCH /api/settings rejects bad theme', r.status === 400, r.status);
await call('PATCH', '/api/settings', { ui_style: 0, theme: 0 });   // restore
if (before) await call('PATCH', '/api/settings', { brightness: before.brightness });

console.log('sd');
r = await call('GET', '/api/sd');
check('GET /api/sd', r.status === 200 && typeof r.json?.present === 'boolean' && 'error' in (r.json || {}), r.json);
const sdUp = !!r.json?.mounted;
if (ROOT === '/sd' && !sdUp) { console.log('SD card not mounted: insert one, or use --root flash'); process.exit(1); }

if (caps.includes('desktop.install')) {
  r = await call('GET', '/api/desktop');
  check('GET /api/desktop', r.status === 200 && typeof r.json?.wanted === 'string' && typeof r.json.run === 'number' && 'zip_on_card' in r.json, r.json);
  r = await call('POST', '/api/desktop/install', { source: 'floppy' });
  check('desktop install: unknown source 400', r.status === 400, r.status);
}

// ---- automation event tap (headless path; sim dev hook, run BEFORE any WebSocket opens) ----
// Proves web_events_dispatch_local reaches an in-process sink with no desktop connected (seat === -1):
// the one thing the JS mock can't show (it has no firmware event bus). See automation-rule-engine.md.
if (DEV) {
  const probe = await call('POST', '/api/_dev/emit', { topic: 'automation.tap.ping' });
  if (probe.status === 200) {
    console.log('automation event tap (headless)');
    const tap1 = probe.json;
    check('tap: seatless event reaches sink',
      tap1?.seat === -1 && tap1.events_seen >= 1 && tap1.last_topic === 'automation.tap.ping', tap1);
    const tap2 = (await call('POST', '/api/_dev/emit', { topic: 'automation.tap.ping2' })).json;
    check('tap: each publish advances the sink',
      tap2?.seat === -1 && tap2.events_seen > tap1.events_seen && tap2.last_topic === 'automation.tap.ping2', tap2);
    // A rule fires headless: save a rule, publish its trigger with NO WebSocket (seat === -1),
    // and assert the notify action ran. This is the whole point of the engine, and the one thing
    // the JS mock can't prove (it has no firmware event bus).
    if (caps.includes('automation')) {
      const FIRE_ID = 'selftest-fire';
      await call('POST', '/api/automation/delete', { id: FIRE_ID });
      await call('POST', '/api/automation/save',
        { id: FIRE_ID, enabled: true, on: 'automation.selftest.fire', do: [{ notify: { title: 'rule fired headless' } }] });
      const em = (await call('POST', '/api/_dev/emit', { topic: 'automation.selftest.fire' })).json;
      await new Promise((x) => setTimeout(x, 400));           // let the UI tick drain + fire
      const notes = (await call('GET', '/api/notify')).json;
      const fired = (notes?.items || []).some((n) => n.title === 'rule fired headless');
      check('rule fires headless (no WebSocket) via the event tap',
        em?.seat === -1 && fired, { seat: em?.seat, items: (notes?.items || []).slice(0, 2) });
      await call('POST', '/api/automation/delete', { id: FIRE_ID });
    }
  } else {
    console.log('automation event tap: /api/_dev/emit absent (mock) — skipped');
  }
}

// ---- events ----
console.log('events');
const wsUrl = BASE.replace(/^http/, 'ws') + '/api/events';
const msgs = [];
const ws = new WebSocket(wsUrl, { headers: { cookie } });
const opened = await new Promise((done) => { ws.onopen = () => done(true); ws.onerror = () => done(false); setTimeout(() => done(false), 3000); });
ws.onmessage = (e) => { try { msgs.push(JSON.parse(e.data)); } catch {} };
check('GET /api/events opens', opened);
await new Promise((x) => setTimeout(x, 300));
check('first event is hello', msgs[0]?.t === 'hello' && msgs[0].d?.api === 1, msgs[0]);

// ---- files ----
console.log(`files (${T})`);
await call('DELETE', `/api/files?path=${q(T)}&recursive=1`);
r = await call('PUT', `/api/files/content?path=${q(T + '/a/b/hello.txt')}`, 'hello watch', { raw: true });
check('PUT creates parent folders', r.status === 200 && r.json?.size === 11, r.json);
r = await call('GET', `/api/files/content?path=${q(T + '/a/b/hello.txt')}`);
check('GET content', r.status === 200 && r.text === 'hello watch', r.text);
r = await call('GET', `/api/files/content?path=${q(T + '/a/b/hello.txt')}`, undefined, { headers: { range: 'bytes=6-' } });
check('GET content with Range', r.status === 206 && r.text === 'watch', `${r.status} ${r.text}`);
r = await call('PUT', `/api/files/content?path=${q(T + '/a/b/hello.txt')}&offset=11`, '!', { raw: true });
check('PUT append at the right offset', r.status === 200 && r.json?.size === 12, r.json);
r = await call('PUT', `/api/files/content?path=${q(T + '/a/b/hello.txt')}&offset=3`, '!', { raw: true });
check('PUT append at a wrong offset: 409 with size', r.status === 409 && r.json?.size === 12, r.json);
r = await call('GET', `/api/files?path=${q(T + '/a/b')}`);
check('list', r.status === 200 && r.json?.entries?.length === 1 && r.json.entries[0].name === 'hello.txt' && r.json.entries[0].dir === false, r.json);
r = await call('POST', '/api/files/mkdir', { path: T + '/c' });
check('mkdir', r.status === 200, r.json);
r = await call('POST', '/api/files/mkdir', { path: T + '/c' });
check('mkdir existing is fine', r.status === 200, r.json);
r = await call('GET', `/api/files?path=${q(T)}`);
check('list: folders first', r.json?.entries?.map((e) => e.name).join() === 'a,c', r.json);
r = await call('POST', '/api/files/move', { from: T + '/a/b/hello.txt', to: T + '/c/hi.txt' });
check('move', r.status === 200, r.json);
r = await call('PUT', `/api/files/content?path=${q(T + '/c/x.txt')}`, 'x', { raw: true });
r = await call('POST', '/api/files/move', { from: T + '/c/x.txt', to: T + '/c/hi.txt' });
check('move onto existing without overwrite: 409', r.status === 409, r.status);
r = await call('POST', '/api/files/move', { from: T + '/c/x.txt', to: T + '/c/hi.txt', overwrite: true });
check('move with overwrite', r.status === 200, r.json);
r = await call('POST', '/api/files/copy', { from: T + '/c/hi.txt', to: T + '/c/copy.txt' });
check('copy file', r.status === 200, r.json);
r = await call('GET', `/api/files/content?path=${q(T + '/c/copy.txt')}`);
check('copy made a readable duplicate', r.status === 200 && r.text === 'x', r.text);
r = await call('GET', `/api/files/content?path=${q(T + '/c/hi.txt')}`);
check('copy leaves the source in place', r.status === 200 && r.text === 'x', r.text);
r = await call('POST', '/api/files/copy', { from: T + '/c/copy.txt', to: T + '/c/hi.txt' });
check('copy onto existing without overwrite: 409', r.status === 409, r.status);
r = await call('POST', '/api/files/copy', { from: T + '/c/copy.txt', to: T + '/c/hi.txt', overwrite: true });
check('copy with overwrite', r.status === 200, r.json);
r = await call('POST', '/api/files/copy', { from: T + '/c', to: T + '/c/inside' });
check('copy a folder into itself: 400', r.status === 400, r.status);
r = await call('POST', '/api/files/copy', { from: T + '/c', to: T + '/d' });
check('copy a folder', r.status === 200, r.json);
r = await call('GET', `/api/files?path=${q(T + '/d')}`);
check('copied folder has its files', r.status === 200 && r.json?.entries?.map((e) => e.name).sort().join() === 'copy.txt,hi.txt', r.json);
r = await call('GET', `/api/files/content?path=${q(T + '/nope.txt')}`);
check('missing file: 404', r.status === 404 && r.json?.error === 'not_found', r.status);
r = await call('GET', `/api/files?path=${q(T + '/../')}`);
check('".." refused: 400', r.status === 400, r.status);
r = await call('GET', `/api/files?path=${q('/etc')}`);
check('unknown root refused: 400', r.status === 400, r.status);
r = await call('DELETE', `/api/files?path=${q(T + '/c')}`);
check('delete non-empty folder without recursive: 409', r.status === 409, r.status);
r = await call('DELETE', `/api/files?path=${q(T)}&recursive=1`);
check('delete recursive', r.status === 200, r.json);
r = await call('GET', `/api/files?path=${q(T)}`);
check('deleted', r.status === 404, r.status);

await new Promise((x) => setTimeout(x, 300));
const ops = msgs.filter((m) => m.t === 'files.changed').map((m) => m.d.op);
check('files.changed events', ['write', 'mkdir', 'move', 'copy', 'delete'].every((o) => ops.includes(o)), ops);
check('events seq increases', msgs.slice(1).every((m, i) => m.seq > msgs[i].seq), msgs.map((m) => m.seq));

// ---- TOTP authenticator (RFC 6238 test vectors, seed "12345678901234567890")
console.log('totp');
const RFC = 'GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ';         // Base32 of the RFC 6238 SHA-1 seed
await call('DELETE', `/api/files?path=${q('/sd/totp')}&recursive=1`);
r = await call('POST', '/api/totp/preview', { secret: RFC, digits: 8, at: 59 });
check('preview matches RFC vector @59', r.status === 200 && r.json?.code === '94287082', r.json);
r = await call('POST', '/api/totp/preview', { secret: RFC, digits: 8, at: 1234567890 });
check('preview matches RFC vector @1234567890', r.json?.code === '89005924', r.json);
r = await call('POST', '/api/totp/preview', { secret: RFC, digits: 8, at: 20000000000 });
check('preview matches RFC vector @20000000000 (64-bit counter)', r.json?.code === '65353130', r.json);
r = await call('POST', '/api/totp/preview', { secret: RFC, at: 59 });
check('preview defaults to 6 digits', r.json?.code === '287082', r.json);
r = await call('POST', '/api/totp/preview', { secret: 'gezd gnbv-gy3t qojq gezdgnbvgy3tqojq', digits: 8, at: 59 });
check('preview normalises spaces/dashes/case', r.json?.code === '94287082', r.json);
r = await call('POST', '/api/totp/preview', { secret: 'not valid 1!0', at: 59 });
check('preview rejects a bad Base32 secret: 400', r.status === 400 && r.json?.error === 'bad_secret', r.json);
r = await call('GET', '/api/totp');
check('totp starts empty', r.status === 200 && Array.isArray(r.json?.accounts) && r.json.accounts.length === 0, r.json);
r = await call('POST', '/api/totp/add', { issuer: 'ACME', account: 'alice', secret: RFC, digits: 8 });
check('add account', r.status === 200 && r.json?.ok === true && r.json?.id === 0, r.json);
r = await call('POST', '/api/totp/add', { issuer: 'bad', account: 'x', secret: RFC, digits: 5 });
check('add rejects digits out of range: 400', r.status === 400, r.status);
r = await call('POST', '/api/totp/add', { issuer: 'bad', account: 'x', secret: RFC, period: 5 });
check('add rejects period out of range: 400', r.status === 400, r.status);
r = await call('POST', '/api/totp/add', { secret: RFC });
check('add requires an issuer or account: 400', r.status === 400, r.status);
r = await call('POST', '/api/totp/add', { issuer: 'bad', secret: 'nope!' });
check('add rejects a bad secret: 400', r.status === 400 && r.json?.error === 'bad_secret', r.json);
r = await call('GET', '/api/totp?at=59');
let acc = r.json?.accounts?.[0];
check('listed account carries the current code, not the secret', acc?.code === '94287082' && acc.issuer === 'ACME' && acc.account === 'alice' && acc.secret === undefined, r.json);
check('remaining_s is within the period', acc && acc.remaining_s === 1, acc);         // 30 - (59 % 30)
r = await call('POST', '/api/totp/add', { issuer: 'GitHub', account: 'bob', secret: RFC });
check('add a second account', r.json?.id === 1, r.json);
r = await call('GET', '/api/totp');
check('both accounts are listed', r.json?.accounts?.length === 2, r.json);
r = await call('POST', '/api/totp/delete', { id: 0 });
check('delete by id', r.status === 200, r.json);
r = await call('GET', '/api/totp?at=59');
check('delete removes the right account and reindexes', r.json?.accounts?.length === 1 && r.json.accounts[0].issuer === 'GitHub' && r.json.accounts[0].code === '287082', r.json);
r = await call('POST', '/api/totp/delete', { id: 9 });
check('delete of a missing id: 404', r.status === 404, r.status);
await call('DELETE', `/api/files?path=${q('/sd/totp')}&recursive=1`);

// ---- wardrive (WiGLE CSV) ----
if (caps.includes('wardrive')) {
  console.log('wardrive');
  await call('DELETE', `/api/files?path=${q('/sd/wardrive')}&recursive=1`);
  r = await call('GET', '/api/wardrive');
  check('wardrive starts stopped and empty', r.status === 200 && r.json?.running === false && r.json.count === 0, r.json);
  r = await call('POST', '/api/wardrive/scan', {});
  check('scan before start: 409 not_running', r.status === 409 && r.json?.error === 'not_running', r.json);
  r = await call('POST', '/api/wardrive/start', {});
  check('start begins a session', r.status === 200 && r.json?.running === true && r.json.count === 0 && typeof r.json.started === 'number', r.json);
  r = await call('POST', '/api/wardrive/scan', {});
  check('scan accepted (202)', r.status === 202 && r.json?.ok === true, r.json);
  // The scan runs off-thread and publishes when done; poll the status until it lands.
  for (let i = 0; i < 40 && !(r.json?.count > 0 && !r.json.scanning); i++) { await new Promise((x) => setTimeout(x, 100)); r = await call('GET', '/api/wardrive'); }
  const firstCount = r.json?.count || 0;
  check('a scan logs networks, each with a GNSS fix', firstCount > 0 && r.json.with_fix === firstCount && r.json.ts > 0, r.json);
  const row = (r.json.networks || [])[0];
  check('a network row carries bssid, channel and a position', !!row && /:/.test(row.bssid || '') && typeof row.channel === 'number' && row.has_fix === true && typeof row.lat === 'number', row);
  const wasCount = row?.count;
  r = await call('POST', '/api/wardrive/scan', {});
  for (let i = 0; i < 40; i++) { await new Promise((x) => setTimeout(x, 100)); r = await call('GET', '/api/wardrive'); if (!r.json.scanning && r.json.ts) break; }
  check('a second scan dedupes by BSSID (count of networks stays)', r.json?.count === firstCount, { before: firstCount, after: r.json?.count });
  check('a re-seen network bumps its sighting count', (r.json.networks || [])[0]?.count > wasCount, { before: wasCount, after: (r.json.networks || [])[0]?.count });
  r = await call('POST', '/api/wardrive/export', {});
  check('export writes a WiGLE CSV', r.status === 200 && r.json?.ok === true && r.json.rows === firstCount && r.json.skipped === 0 && /^\/sd\/wardrive\//.test(r.json.path || ''), r.json);
  const csvPath = r.json.path;
  r = await call('GET', `/api/files/content?path=${q(csvPath)}`);
  const lines = (r.text || '').split('\n');
  check('CSV has the WigleWifi pre-header', r.status === 200 && lines[0].startsWith('WigleWifi-1.6,appRelease='), lines[0]);
  check('CSV has the standard column header', lines[1] === 'MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type', lines[1]);
  check('CSV data rows match the exported count', lines.filter((l) => /,WIFI$/.test(l)).length === firstCount, lines.length);
  check('a CSV data row is well formed (MAC, AuthMode brackets, WIFI type)', /^([0-9a-f]{2}:){5}[0-9a-f]{2},.*,\[.*\],\d{4}-\d\d-\d\d \d\d:\d\d:\d\d,\d+,-?\d+,/.test(lines[2]) && lines[2].endsWith(',WIFI'), lines[2]);
  r = await call('POST', '/api/wardrive/export', { path: '/sd/wardrive/custom.csv' });
  check('export honours an explicit path', r.status === 200 && r.json?.path === '/sd/wardrive/custom.csv', r.json);
  r = await call('POST', '/api/wardrive/export', { path: '/etc/passwd' });
  check('export refuses a path outside /sd and /flash', r.status === 400, r.status);
  r = await call('POST', '/api/wardrive/stop', {});
  check('stop ends the session', r.status === 200 && r.json?.running === false, r.json);
  r = await call('POST', '/api/wardrive/clear', {});
  check('clear empties the catalogue', r.status === 200 && r.json?.count === 0, r.json);
  await call('DELETE', `/api/files?path=${q('/sd/wardrive')}&recursive=1`);
}

// ---- screen, input, display
console.log('screen');
const decodeRle = (buf) => { let n = 0; for (let i = 0; i + 3 < buf.length; i += 4) n += buf.readUInt16LE(i); return n; };
let sr = await fetch(`${BASE}/api/screen`, { headers: { cookie } });
let sw = +sr.headers.get('x-width'), sh = +sr.headers.get('x-height');
let sbuf = Buffer.from(await sr.arrayBuffer());
const etag1 = sr.headers.get('etag');
check('GET /api/screen (rle565)', sr.status === 200 && sw > 0 && sh > 0 && decodeRle(sbuf) === sw * sh, { status: sr.status, sw, sh, px: decodeRle(sbuf) });
sr = await fetch(`${BASE}/api/screen`, { headers: { cookie, 'if-none-match': etag1 } });
check('screen ETag: 304, or a new frame with a new ETag', sr.status === 304 || (sr.status === 200 && sr.headers.get('etag') !== etag1), sr.status);
sr = await fetch(`${BASE}/api/screen?format=rgb565`, { headers: { cookie } });
sbuf = Buffer.from(await sr.arrayBuffer());
check('GET /api/screen?format=rgb565', sr.status === 200 && sbuf.length === sw * sh * 2, sbuf.length);
r = await call('GET', '/api/screen?format=png');
check('unknown screen format: 400', r.status === 400, r.status);
r = await call('POST', '/api/input', { type: 'tap', x: sw + 5, y: 10 });
check('tap outside the screen: 400', r.status === 400, r.status);
r = await call('POST', '/api/input', { type: 'pinch' });
check('unknown input type: 400', r.status === 400, r.status);
r = await call('POST', '/api/input', { type: 'button', name: 'wake' });
check('POST /api/input button wake', r.status === 200, r.json);
if (DEV) {
  r = await call('POST', '/api/input', { type: 'tap', x: 3, y: 4 });
  const last = (await call('GET', '/api/_dev/input')).json;
  check('POST /api/input tap reaches the watch', r.status === 200 && last?.type === 'tap' && last.x === 3 && last.y === 4, last);
}
r = await call('POST', '/api/display', { brightness: 'x' });
check('display: bad brightness 400', r.status === 400, r.status);
r = await call('POST', '/api/display', { on: true });
check('POST /api/display on', r.status === 200, r.json);

// ---- tools (P4): each block runs only when the watch lists the capability
const sleep = (ms) => new Promise((x) => setTimeout(x, ms));
const waitMsg = async (pred, ms = 4000) => { const end = Date.now() + ms; while (Date.now() < end) { const m = msgs.find(pred); if (m) return m; await sleep(100); } return null; };
const busyCheck = async (name, app, method, path, body) => {
  if (!DEV) return;
  await call('POST', '/api/_dev/app', { name: app });
  const b = await call(method, path, body);
  await call('POST', '/api/_dev/app', { name: '' });
  check(`${name}: 503 busy while ${app} is open on the watch`, b.status === 503 && b.json?.error === 'busy' && b.json.app === app, b.json);
};
const b64 = (s) => Buffer.from(s).toString('base64');
const download = async (path) => Buffer.from(await (await fetch(`${BASE}/api/files/content?path=${q(path)}`, { headers: { cookie } })).arrayBuffer());

if (caps.includes('monitor')) {
  console.log('monitor');
  r = await call('GET', '/api/monitor');
  check('GET /api/monitor', r.status === 200 && typeof r.json?.uptime_s === 'number' && typeof r.json.mem?.heap_free === 'number' &&
    typeof r.json.battery?.percent === 'number' && typeof r.json.app === 'string', r.json);
  check('monitor reports internal RAM (free, largest block)',
    Number.isInteger(r.json?.mem?.heap_internal_free) && Number.isInteger(r.json.mem.heap_internal_largest) &&
    r.json.mem.heap_internal_largest <= r.json.mem.heap_internal_free, r.json?.mem);
  check('monitor reports the PSRAM statics that fell back to internal RAM (none)',
    r.json?.mem?.psram_static_fallback === 0, r.json?.mem);
  check('monitor reports task stack headroom',
    Array.isArray(r.json?.tasks) && r.json.tasks.length > 0 &&
    r.json.tasks.every(t => typeof t.name === 'string' && t.name.length > 0 && Number.isInteger(t.stack_free) && t.stack_free >= 0),
    r.json?.tasks);
  check('monitor reports the web worker tasks within their cap',
    Number.isInteger(r.json?.workers?.running) && Number.isInteger(r.json.workers.waiting) && r.json.workers.max >= 1 &&
    r.json.workers.running >= 0 && r.json.workers.running <= r.json.workers.max && r.json.workers.waiting >= 0, r.json?.workers);
  check('monitor reports internal RAM after each start-up step, in time order',
    Array.isArray(r.json?.boot) && r.json.boot.length > 0 && r.json.boot.at(-1).step === 'ready' &&
    r.json.boot.every((b, i, a) => typeof b.step === 'string' && b.step.length > 0 && Number.isInteger(b.ms) &&
      Number.isInteger(b.free) && Number.isInteger(b.largest) && b.largest <= b.free && (i === 0 || b.ms >= a[i - 1].ms)),
    r.json?.boot);
  r = await call('GET', '/api/logs');
  check('GET /api/logs', r.status === 200 && Array.isArray(r.json?.lines) && typeof r.json.next === 'number', r.json);
  const next = r.json?.next ?? 0;
  r = await call('GET', `/api/logs?after=${next}`);
  check('logs after next: only newer lines', r.status === 200 && r.json.lines.every((l) => l.n > next), r.json);
  r = await call('GET', `/api/logs?after=${next + 100000}`);       // a browser that knew the watch before it restarted
  check('logs after a number not reached yet: no lines, and where to go on', r.status === 200 &&
    r.json?.lines?.length === 0 && r.json.next >= next && r.json.next < next + 100000, r.json);
}

if (caps.includes('monitor') && caps.includes('term')) {
  const MARK = 'selftest-logs';
  for (const i of [1, 2]) await call('POST', '/api/notify', { title: `${MARK}-${i}` });
  const texts = async () => (await call('GET', '/api/logs')).json.lines.map((l) => l.text);
  const before = await texts();
  const shown = ((await call('POST', '/api/term', { cwd: '/', line: 'logs 200' })).json?.output || '').split('\n').slice(0, -1);
  const after = await texts();
  check('the Terminal shows the lines of the log, oldest first', shown.length > 1 && shown.length <= 200 &&
    [before, after].some((lines) => lines.join('\n') === shown.join('\n')), shown.slice(-3));
  const marks = shown.filter((l) => l.includes(MARK));
  check('the Terminal shows the newest lines last', marks.length === 2 && marks[0].includes(`${MARK}-1`) && marks[1].includes(`${MARK}-2`), marks);
  const three = (await call('POST', '/api/term', { cwd: '/', line: 'logs 3' })).json?.output || '';
  check('logs 3 shows three lines', three.split('\n').length === 4 && three.endsWith('\n'), three);
}

if (caps.includes('memory')) await testMemory({ call, check, dev: DEV });

if (caps.includes('notify')) {
  console.log('notify');
  r = await call('POST', '/api/notify', { title: '' });
  check('notify: empty title 400', r.status === 400, r.status);
  r = await call('POST', '/api/notify', { title: 'x', level: 'loud' });
  check('notify: unknown level 400', r.status === 400, r.status);
  r = await call('POST', '/api/notify', { id: 'api-test', title: 'API test', body: 'hello from the test', level: 'info', vibrate: false });
  check('POST /api/notify', r.status === 200 && r.json?.ok && r.json.id === 'api-test', r.json);
  const ev = await waitMsg((m) => m.t === 'notify' && m.d.id === 'api-test');
  check('notify event', ev && ev.d.title === 'API test' && typeof ev.d.ts === 'number', ev);
  r = await call('POST', '/api/notify', { title: 'no id' });
  check('notify without id gets one', r.status === 200 && typeof r.json?.id === 'string' && r.json.id.length > 0, r.json);
  r = await call('GET', '/api/notify');
  check('GET /api/notify: newest first', r.status === 200 && r.json?.items?.[0]?.title === 'no id' && r.json.items.some((n) => n.id === 'api-test'), r.json);
}

if (caps.includes('sensors.imu')) {
  console.log('sensors');
  r = await call('GET', '/api/sensors');
  check('GET /api/sensors', r.status === 200 && typeof r.json?.imu?.roll === 'number' && typeof r.json.imu.heading === 'number' &&
    'accel' in r.json.imu && 'steps' in r.json && typeof r.json.seq === 'number', r.json);
  await sleep(600);
  const r2 = await call('GET', '/api/sensors');
  check('sensors: new samples arrive', r2.json?.seq > r.json?.seq, [r.json?.seq, r2.json?.seq]);
}

if (caps.includes('gnss')) {
  console.log('gnss');
  r = await call('GET', '/api/gnss');
  const g = r.json;
  check('GET /api/gnss', r.status === 200 && typeof g?.fix === 'boolean' && Array.isArray(g.satellites) && typeof g.sats === 'number' &&
    ['ok', 'open', 'short', 'unknown'].includes(g.antenna), g);
  check('gnss: position only with a fix', g?.fix ? typeof g.lat === 'number' && typeof g.lon === 'number' : g?.lat === null, g);
  if (DEV) {
    const ev = await waitMsg((m) => m.t === 'gnss.fix', 3000);
    check('gnss.fix event while polled', ev && typeof ev.d.fix === 'boolean' && 'lat' in ev.d && 'sats' in ev.d, ev);
  }
}

if (caps.includes('lora')) {
  console.log('lora');
  r = await call('GET', '/api/lora/config');
  const cfg = r.json;
  check('GET /api/lora/config', r.status === 200 && typeof cfg?.freq === 'number' && typeof cfg.sf === 'number' && typeof cfg.listen === 'boolean', cfg);
  for (const [k, v] of [['sf', 13], ['bw', 99], ['freq', 1200], ['cr', 9], ['power', 30], ['sync_word', 300]]) {
    r = await call('PATCH', '/api/lora/config', { [k]: v });
    check(`lora config: bad ${k} 400`, r.status === 400, r.status);
  }
  r = await call('PATCH', '/api/lora/config', { sf: 9, bw: 250, listen: true });
  check('PATCH /api/lora/config', r.status === 200 && r.json?.sf === 9 && r.json.bw === 250 && r.json.listen === true && r.json.freq === cfg?.freq, r.json);
  r = await call('POST', '/api/lora/send', { text: '' });
  check('lora send: empty 400', r.status === 400, r.status);
  r = await call('POST', '/api/lora/send', { text: 'x'.repeat(256) });
  check('lora send: over 255 bytes 400', r.status === 400, r.status);
  r = await call('POST', '/api/lora/send', { text: 'hello lora' });
  check('POST /api/lora/send text', r.status === 200 && r.json?.len === 10, r.json);
  r = await call('POST', '/api/lora/send', { data_b64: b64('\x01\x02\x03') });
  check('POST /api/lora/send data_b64', r.status === 200 && r.json?.len === 3, r.json);
  if (DEV) {
    await call('POST', '/api/_dev/lora', { text: 'from afar', rssi: -88, snr: 7 });
    const ev = await waitMsg((m) => m.t === 'lora.rx' && Buffer.from(m.d.data_b64 || '', 'base64').toString() === 'from afar');
    check('lora.rx event', ev && ev.d.dir === 'rx' && ev.d.rssi === -88 && ev.d.len === 9, ev);
  }
  r = await call('GET', '/api/lora/log');
  const pk = r.json?.packets || [];
  check('GET /api/lora/log', r.status === 200 && pk.some((p) => p.dir === 'tx' && Buffer.from(p.data_b64, 'base64').toString() === 'hello lora' && p.rssi === null), pk.slice(-4));
  check('lora log: oldest first', pk.every((p, i) => !i || p.n > pk[i - 1].n), pk.map((p) => p.n));
  await busyCheck('lora', 'Walkie', 'POST', '/api/lora/send', { text: 'x' });
  await busyCheck('lora', 'Walkie Talkie', 'POST', '/api/lora/send', { text: 'x' });   // Walkie's name on the watch
  if (cfg) await call('PATCH', '/api/lora/config', { sf: cfg.sf, bw: cfg.bw, listen: cfg.listen });
}

if (caps.includes('nfc')) {
  console.log('nfc');
  r = await call('POST', '/api/nfc/scan', { seconds: 0 });
  check('nfc scan: bad seconds 400', r.status === 400, r.status);
  await busyCheck('nfc', 'NFC', 'POST', '/api/nfc/scan', { seconds: 5 });
  r = await call('POST', '/api/nfc/scan', { seconds: 10 });
  check('POST /api/nfc/scan', r.status === 200 && r.json?.ok, r.json);
  const st = await waitMsg((m) => m.t === 'nfc.state' && m.d.scanning === true);
  check('nfc.state scanning', !!st, st);
  r = await call('GET', '/api/nfc');
  check('GET /api/nfc scanning', r.status === 200 && r.json?.scanning === true && 'last' in r.json, r.json);
  if (DEV) {
    await call('POST', '/api/_dev/nfc', { uid: '04:a1:b2:c3:d4:e5:f6', type: 'NTAG215', text: 'hi tag' });
    const ev = await waitMsg((m) => m.t === 'nfc.tag' && m.d.uid === '04:a1:b2:c3:d4:e5:f6');
    check('nfc.tag event', ev && ev.d.type === 'NTAG215' && ev.d.ndef?.some((x) => x.kind === 'text' && x.value === 'hi tag'), ev);
  }
  r = await call('POST', '/api/nfc/stop', {});
  check('POST /api/nfc/stop', r.status === 200, r.json);
  r = await call('GET', '/api/nfc');
  check('nfc stopped', r.json?.scanning === false, r.json);
}

if (caps.includes('recorder')) {
  console.log('recorder');
  const RP = `${T}-rec/a.wav`;
  r = await call('POST', '/api/recorder/start', { path: `${T}-rec/a.mp3` });
  check('recorder: path must be .wav', r.status === 400, r.status);
  r = await call('POST', '/api/recorder/stop', {});
  check('recorder: stop when idle 409', r.status === 409, r.status);
  await busyCheck('recorder', 'Player', 'POST', '/api/recorder/start', { path: RP });
  await busyCheck('recorder', 'Net Radio', 'POST', '/api/recorder/start', { path: RP });
  r = await call('POST', '/api/recorder/start', { path: RP, max_s: 5 });
  check('POST /api/recorder/start', r.status === 200 && r.json?.path === RP, r.json);
  r = await call('POST', '/api/recorder/start', { path: RP });
  check('recorder: start twice 409', r.status === 409, r.status);
  await sleep(1200);
  r = await call('GET', '/api/recorder');
  check('GET /api/recorder recording', r.json?.state === 'recording' && r.json.elapsed_ms > 500 && typeof r.json.level === 'number', r.json);
  check('recorder events', !!(await waitMsg((m) => m.t === 'recorder' && m.d.state === 'recording')), msgs.filter((m) => m.t === 'recorder').length);
  r = await call('POST', '/api/recorder/stop', {});
  check('POST /api/recorder/stop', r.status === 200 && r.json?.duration_ms >= 1000 && r.json.size > 44, r.json);
  const wav = await download(RP);
  const pcm = wav.length - 44;
  check('recording is a 16 kHz mono WAV of that length', wav.toString('ascii', 0, 4) === 'RIFF' && wav.toString('ascii', 8, 12) === 'WAVE' &&
    wav.readUInt32LE(24) === 16000 && wav.readUInt16LE(22) === 1 && wav.readUInt32LE(40) === pcm && Math.abs(pcm / 32 - (r.json?.duration_ms || 0)) < 300,
    { len: wav.length, rate: wav.length > 28 && wav.readUInt32LE(24), dur: r.json?.duration_ms });
  if (caps.includes('audio.play')) {
    r = await call('POST', '/api/audio/play', { path: `${T}-rec/none.wav` });
    check('audio play: missing 404', r.status === 404, r.status);
    r = await call('POST', '/api/audio/play', { path: RP });
    check('POST /api/audio/play', r.status === 200, r.json);
    r = await call('GET', '/api/audio');
    check('GET /api/audio playing', r.json?.playing === true && r.json.path === RP && typeof r.json.volume === 'number', r.json);
    const vol = r.json?.volume;
    r = await call('PATCH', '/api/audio', { volume: 101 });
    check('audio volume out of range 400', r.status === 400, r.status);
    r = await call('PATCH', '/api/audio', { volume: 40 });
    check('PATCH /api/audio volume', r.status === 200 && Math.abs(r.json?.volume - 40) <= 1, r.json);
    if (typeof vol === 'number') await call('PATCH', '/api/audio', { volume: vol });
    r = await call('POST', '/api/audio/stop', {});
    check('POST /api/audio/stop', r.status === 200, r.json);
    r = await call('GET', '/api/audio');
    check('audio stopped', r.json?.playing === false, r.json);
  }
  await call('DELETE', `/api/files?path=${q(T + '-rec')}&recursive=1`);
}

if (caps.includes('wifi.scan')) {
  console.log('wifi scan');
  r = await call('GET', '/api/wifi/scan');
  check('GET /api/wifi/scan', r.status === 200 && typeof r.json?.scanning === 'boolean' && Array.isArray(r.json.networks) && 'ts' in r.json, r.json);
  r = await call('POST', '/api/wifi/scan', {});
  check('POST /api/wifi/scan: 202', r.status === 202 && r.json?.ok, r.json);
  const ev = await waitMsg((m) => m.t === 'wifi.scan' && m.d.scanning === false, 15000);
  const n = ev?.d?.networks || [];
  check('wifi.scan event with networks', ev && typeof ev.d.ts === 'number' && n.length > 0 &&
    n.every((x) => typeof x.ssid === 'string' && typeof x.rssi === 'number' && typeof x.auth === 'string' && typeof x.channel === 'number'), ev?.d);
  check('wifi: strongest first', n.every((x, i) => !i || x.rssi <= n[i - 1].rssi), n.map((x) => x.rssi));
  r = await call('GET', '/api/wifi/scan');
  check('GET /api/wifi/scan keeps the result', r.json?.scanning === false && r.json.networks.length === n.length, r.json);
}

if (caps.includes('ble.scan')) {
  console.log('ble scan');
  // GET shape is well-formed whatever the scan state (scanning flag, device list, ts present).
  r = await call('GET', '/api/ble/scan');
  check('GET /api/ble/scan shape', r.status === 200 && typeof r.json?.scanning === 'boolean' && Array.isArray(r.json.devices) && 'ts' in r.json && 'outcome' in r.json, r.json);
  r = await call('POST', '/api/ble/scan', { seconds: 99 });
  check('ble scan: bad seconds 400', r.status === 400, r.status);
  r = await call('POST', '/api/ble/scan', { seconds: 0 });
  check('ble scan: less than a second 400', r.status === 400, r.status);
  r = await call('POST', '/api/ble/scan', { seconds: 'five' });
  check('ble scan: seconds as a word 400', r.status === 400, r.status);
  await busyCheck('ble', 'BLE Scan', 'POST', '/api/ble/scan', { seconds: 1 });
  await busyCheck('ble', 'BLE Scanner', 'POST', '/api/ble/scan', { seconds: 1 });   // BLE Scan's name on the watch
  // A second POST while a scan is running JOINS it rather than starting another: still 202, and only
  // one result event lands (DesktopScan::begin() returns false for the second caller).
  const bleEvents = () => msgs.filter((m) => m.t === 'ble.scan' && m.d.scanning === false).length;
  const n0 = bleEvents();
  r = await call('POST', '/api/ble/scan', { seconds: 3 });
  check('POST /api/ble/scan: 202', r.status === 202 && r.json?.ok, r.json);
  r = await call('GET', '/api/ble/scan');
  check('GET /api/ble/scan while scanning', r.status === 200 && r.json?.scanning === true, r.json);
  r = await call('POST', '/api/ble/scan', { seconds: 3 });
  check('ble: second POST while scanning is accepted (joins the running scan)', r.status === 202 && r.json?.ok, r.json);
  r = await call('GET', '/api/ble/scan');
  check('ble: still a single scan running (not restarted)', r.status === 200 && r.json?.scanning === true, r.json);
  const ev = await waitMsg((m) => m.t === 'ble.scan' && m.d.scanning === false, 15000);
  const d = ev?.d?.devices || [];
  check('ble.scan event with devices', ev && ev.d.outcome === 'complete' && typeof ev.d.ts === 'number' &&
    d.every((x) => typeof x.addr === 'string' && typeof x.name === 'string' && typeof x.rssi === 'number' &&
      typeof x.mfr === 'string' && Array.isArray(x.services) && x.services.every((s) => typeof s === 'string') &&
      typeof x.connectable === 'boolean'), ev?.d);
  check('ble: strongest first', d.every((x, i) => !i || x.rssi <= d[i - 1].rssi), d.map((x) => x.rssi));
  check('ble: the two joined POSTs produced exactly one result event', bleEvents() === n0 + 1, { before: n0, after: bleEvents() });
  // After the scan the result is kept for later GETs (idle, same device list as the event).
  r = await call('GET', '/api/ble/scan');
  check('GET /api/ble/scan keeps the result', r.status === 200 && r.json?.scanning === false && r.json.devices.length === d.length && typeof r.json.ts === 'number', r.json);
  // How the next scan ends can only be chosen on the mock. The watch's own code for it has host tests (desktop_scan_test.cpp).
  const scanThatEnds = async (how) => {
    const hook = await call('POST', '/api/_dev/ble-scan', how);
    if (hook.status !== 200) return null;
    const from = msgs.length;
    await call('POST', '/api/ble/scan', { seconds: 1 });
    return (await waitMsg((m) => msgs.indexOf(m) >= from && m.t === 'ble.scan' && m.d.scanning === false, 5000))?.d;
  };
  const canChoose = (await call('POST', '/api/_dev/ble-scan', { outcome: 'complete' })).status === 200;
  if (DEV && IS_MOCK) check('ble: the mock lets a test choose how a scan ends', canChoose);
  else if (!canChoose) console.log('ble scan that fails, is stopped or hears nothing: /api/_dev/ble-scan absent (simulator, watch) — skipped');
  if (canChoose) {
    const failed = await scanThatEnds({ outcome: 'failed' });
    check('ble: a scan that fails says so and keeps the last result', failed?.outcome === 'failed' && failed.ts === ev.d.ts && failed.devices.length === d.length, failed);
    const stopped = await scanThatEnds({ outcome: 'stopped' });
    check('ble: a scan that an app on the watch ends says so and keeps the last result', stopped?.outcome === 'stopped' && stopped.ts === ev.d.ts && stopped.devices.length === d.length, stopped);
    const empty = await scanThatEnds({ outcome: 'complete', empty: true });
    check('ble: a scan that hears nothing is a complete one without devices', empty?.outcome === 'complete' && empty.ts >= ev.d.ts && empty.devices.length === 0, empty);
    const again = await scanThatEnds({ outcome: 'complete' });
    check('ble: ...and the next one lists devices again', again?.outcome === 'complete' && again.devices.length === d.length, again);
  }
}

if (caps.includes('link.espnow')) {
  console.log('link (esp-now)');
  r = await call('GET', '/api/link');
  check('GET /api/link', r.status === 200 && typeof r.json?.enabled === 'boolean' && Array.isArray(r.json.peers) &&
    typeof r.json.mac === 'string' && 'transfer' in r.json, r.json);
  r = await call('POST', '/api/link/enable', { on: true });
  check('POST /api/link/enable', r.status === 200 && r.json?.enabled === true, r.json);
  let peerMac = null;
  if (DEV) {
    await call('POST', '/api/_dev/link', { peer: 'T-Test-01' });
    const ev = await waitMsg((m) => m.t === 'link' && m.d.peers?.some((p) => p.name === 'T-Test-01'), 3000);
    peerMac = ev?.d?.peers?.find((p) => p.name === 'T-Test-01')?.mac
      || (await call('GET', '/api/link')).json?.peers?.find((p) => p.name === 'T-Test-01')?.mac;
    check('a peer appears after a hello', !!peerMac, ev?.d?.peers);
  }
  r = await call('POST', '/api/link/send', { path: '/sd/nope/x.bin', to_mac: 'aa:bb:cc:dd:ee:00' });
  check('link send to unknown peer: 404', r.status === 404 || r.status === 503, r.status);
  if (DEV && peerMac) {
    await call('PUT', `/api/files/content?path=${q(T + '-link/gift.bin')}`, 'x'.repeat(2000), { raw: true });
    r = await call('POST', '/api/link/send', { path: T + '-link/gift.bin', to_mac: peerMac });
    check('POST /api/link/send', r.status === 202 && r.json?.ok, r.json);
    const done = await waitMsg((m) => m.t === 'link' && m.d.transfer?.dir === 'tx' && m.d.transfer.state === 'done', 6000);
    check('link transfer reaches done', !!done, done?.d?.transfer);
    await call('DELETE', `/api/files?path=${q(T + '-link')}&recursive=1`);
    // incoming file
    await call('POST', '/api/_dev/link', { rx: { name: 'from-afar.bin', size: 1500 } });
    const rx = await waitMsg((m) => m.t === 'files.changed' && /\/sd\/data\/link\//.test(m.d.path || ''), 3000);
    check('an incoming file lands in /sd/data/link and fires files.changed', !!rx, rx?.d);
  }
  await call('POST', '/api/link/enable', { on: false });
}

if (caps.includes('usb.hid')) {
  console.log('usb hid');
  if (DEV) await call('POST', '/api/_dev/hid', { available: false });
  r = await call('GET', '/api/hid');
  check('GET /api/hid', r.status === 200 && typeof r.json?.available === 'boolean' && r.json.state === 'idle', r.json);
  r = await call('POST', '/api/hid/type', { text: 'hello' });
  check('hid type with no host: 503 hid_unavailable', r.status === 503 && r.json?.error === 'hid_unavailable', r.json);
  if (DEV) {
    await call('POST', '/api/_dev/hid', { available: true });
    r = await call('GET', '/api/hid');
    check('hid becomes available', r.json?.available === true, r.json);
    await busyCheck('hid', 'BadUSB', 'POST', '/api/hid/type', { text: 'x' });
    r = await call('POST', '/api/hid/type', { text: '' });
    check('hid type empty: 400', r.status === 400, r.status);
    r = await call('POST', '/api/hid/type', { text: 'typed over USB' });
    check('POST /api/hid/type', r.status === 200, r.json);
    r = await call('POST', '/api/hid/run', { text: 'STRING hello world\nENTER\nDELAY 20\nGUI r' });
    check('POST /api/hid/run', r.status === 202, r.json);
    check('hid goes to armed/running', !!(await waitMsg((m) => m.t === 'hid' && (m.d.state === 'armed' || m.d.state === 'running'), 3000)), null);
    r = await call('GET', '/api/hid');
    check('hid reports the script lines', r.json?.lines === 4 && (r.json.state === 'armed' || r.json.state === 'running'), r.json);
    r = await call('POST', '/api/hid/run', { text: 'STRING again' });
    check('hid run while running: 409', r.status === 409, r.status);
    r = await call('POST', '/api/hid/stop', {});
    check('POST /api/hid/stop', r.status === 200, r.json);
    check('hid returns to idle', !!(await waitMsg((m) => m.t === 'hid' && m.d.state === 'idle', 3000)), null);
  }
}

if (caps.includes('wifi.tools')) {
  console.log('wifi tools');
  r = await call('GET', '/api/net');
  check('GET /api/net', r.status === 200 && typeof r.json?.connected === 'boolean' && typeof r.json.mac === 'string', r.json);
  r = await call('POST', '/api/net/resolve', { host: 'example.com' });
  check('POST /api/net/resolve', r.status === 200 && r.json?.ok === true && typeof r.json.ip === 'string' && typeof r.json.ms === 'number', r.json);
  r = await call('POST', '/api/net/resolve', { host: 'definitelynotahost' });
  check('resolve a bad name: ok false', r.status === 200 && r.json?.ok === false, r.json);
  r = await call('POST', '/api/net/tcp', { host: 'example.com', port: 70000 });
  check('tcp bad port: 400', r.status === 400, r.status);
  r = await call('POST', '/api/net/tcp', { host: 'example.com', port: 80 });
  check('POST /api/net/tcp', r.status === 200 && typeof r.json?.ok === 'boolean' && typeof r.json.ms === 'number', r.json);
  await busyCheck('net', 'WiFi Analyzer', 'GET', '/api/net/channels');
  r = await call('GET', '/api/net/channels');
  check('GET /api/net/channels', r.status === 200 && typeof r.json?.best === 'number' && Array.isArray(r.json.channels) &&
    r.json.channels.length >= 11 && r.json.channels.every((c) => typeof c.channel === 'number' && typeof c.count === 'number' && typeof c.score === 'number') &&
    Array.isArray(r.json.aps), r.json);
}

if (caps.includes('ota')) {
  console.log('ota');
  r = await call('GET', '/api/ota');
  check('GET /api/ota', r.status === 200 && typeof r.json?.slot === 'string' && typeof r.json.other_slot === 'string' &&
    r.json.state === 'idle' && typeof r.json.can_rollback === 'boolean' && r.json.progress, r.json);
  r = await call('POST', '/api/ota/commit', {});
  check('ota commit with nothing uploaded: 409', r.status === 409, r.status);
  const fw = Buffer.alloc(4096, 0xA5);
  r = await call('POST', '/api/ota/upload', fw, { raw: true });
  check('POST /api/ota/upload', r.status === 200 && r.json?.size === 4096, r.json);
  r = await call('GET', '/api/ota');
  check('ota ready after upload', r.json?.state === 'ready', r.json);
  r = await call('POST', '/api/ota/upload', Buffer.alloc(3), { raw: true });
  check('ota upload a too-small image: 400 bad_image', r.status === 400 && r.json?.error === 'bad_image', r.json);
  // commit: the mock/sim must not reboot; it logs and resets to idle
  r = await call('POST', '/api/ota/upload', fw, { raw: true });
  check('ota re-upload to ready', r.status === 200, r.json);
  r = await call('POST', '/api/ota/commit', {});
  check('POST /api/ota/commit', r.status === 200 && r.json?.ok, r.json);
  r = await call('POST', '/api/ota/rollback', {});
  check('POST /api/ota/rollback', r.status === 200 || r.status === 409, r.status);
}

// ---- scripting engine (web_tool_script.cpp; shares term_exec and the /sd sandbox) ----
console.log('scripting');
check('caps has script', caps.includes('script'), caps);
const srun = async (source) => (await call('POST', '/api/script/run', { source })).json?.output ?? '';
check('echo + variable expansion', (await srun('x=hi; echo "x is $x"')) === 'x is hi\n');
check('for over a word list', (await srun('for d in a b c; do echo $d; done')) === 'a\nb\nc\n');
check('while + $(( )) arithmetic', (await srun('n=3; while [ $n -gt 0 ]; do echo $n; n=$((n-1)); done')) === '3\n2\n1\n');
check('if / elif / else with test', (await srun('if [ 2 -gt 5 ]; then echo A; elif [ -d /sd ]; then echo B; else echo C; fi')) === 'B\n');
check('&& and || short-circuit on status', (await srun('false && echo no; true || echo no2; echo done $?')) === 'done 0\n');
check('single quotes are literal', (await srun("y=5; echo '$y'")) === '$y\n');
check('# comment ignored', (await srun('echo one # trailing\n# whole line\necho two')) === 'one\ntwo\n');
check('help lists the language', (await srun('help')).includes('sh-like language'));
check('parse error is reported', (await srun('if true; then echo hi')).startsWith("script: if: missing 'fi'"));
check('unknown command falls through to the shell', (await srun('frobnicate')).includes('command not found'));
// real command exit status feeds $? / if / while / && / || (not just test)
check('command not found sets $? = 127', (await srun('frobnicate\necho $?')).endsWith('127\n'));
check('a failed command sets $? = 1', (await srun('cd /nope\necho $?')).endsWith('1\n'));
check('a successful command sets $? = 0', (await srun('cd /sd\necho $?')) === '0\n');
check('if branches on a real command', (await srun('if cd /sd; then echo yes; else echo no; fi')) === 'yes\n');
check('if else branches on a failed command', (await srun('if cd /nope; then echo yes; else echo no; fi')).endsWith('no\n'));
check('&& runs only after success', (await srun('cd /sd && echo here')) === 'here\n');
check('|| runs only after failure', (await srun('cd /sd || echo skip; echo done')) === 'done\n');
r = await call('POST', '/api/script/save', { name: 'bad name.scr', source: 'echo x' });
check('save rejects a bad name', r.status === 400 && r.json?.error === 'bad_name', r.json);
r = await call('POST', '/api/script/save', { name: 'api-test.scr', source: 'echo from-saved\nstatus\n' });
check('POST /api/script/save', r.status === 200 && r.json?.ok === true && r.json.name === 'api-test.scr', r.json);
r = await call('GET', '/api/script/list');
check('GET /api/script/list shows the saved script', r.status === 200 && (r.json?.scripts || []).some((s) => s.name === 'api-test.scr'), r.json);
r = await call('GET', `/api/script/read?name=api-test.scr`);
check('GET /api/script/read returns the source', r.status === 200 && r.json?.source?.startsWith('echo from-saved'), r.json);
check('a saved script runs the same', (await srun('echo from-saved\nstatus\n')).startsWith('from-saved\n'));
r = await call('GET', `/api/script/read?name=missing.scr`);
check('read of a missing script is 404', r.status === 404, r.status);
r = await call('POST', '/api/script/delete', { name: 'api-test.scr' });
check('POST /api/script/delete', r.status === 200 && r.json?.ok === true, r.json);
r = await call('GET', '/api/script/list');
check('deleted script is gone', !(r.json?.scripts || []).some((s) => s.name === 'api-test.scr'), r.json);

// ---- automation (headless rule engine; CRUD plane, mirrored sim + mock) ----
if (caps.includes('automation')) {
  console.log('automation (rule CRUD)');
  const RID = 'api-test-rule';
  const rule = { id: RID, enabled: true, on: 'battery', if: { level: { lt: 20 } }, do: [{ notify: { title: 'Low battery' } }] };
  await call('POST', '/api/automation/delete', { id: RID });      // clean slate from a prior run
  r = await call('POST', '/api/automation/save', rule);
  check('POST /api/automation/save', r.status === 200 && r.json?.ok === true && r.json.id === RID && r.json.size > 0, r.json);
  r = await call('GET', '/api/automation/list');
  const listed = (r.json?.rules || []).find((x) => x.id === RID);
  check('saved rule appears in list with summary', r.status === 200 && listed && listed.enabled === true && listed.on === 'battery', r.json);
  r = await call('GET', `/api/automation/read?id=${RID}`);
  check('GET /api/automation/read round-trips the rule', r.status === 200 && r.json?.id === RID &&
    r.json.rule?.on === 'battery' && r.json.rule?.if?.level?.lt === 20 && Array.isArray(r.json.rule?.do), r.json);
  r = await call('POST', '/api/automation/save', { enabled: true, on: 'net' });
  check('save without an id is rejected', r.status === 400 && r.json?.error === 'bad_name', r.json);
  r = await call('POST', '/api/automation/save', { id: '../escape', on: 'net' });
  check('save with a path-traversal id is rejected', r.status === 400 && r.json?.error === 'bad_name', r.json);
  r = await call('GET', '/api/automation/read?id=no-such-rule');
  check('read of a missing rule is 404', r.status === 404 && r.json?.error === 'not_found', r.json);
  r = await call('POST', '/api/automation/delete', { id: RID });
  check('POST /api/automation/delete', r.status === 200 && r.json?.ok === true, r.json);
  r = await call('GET', '/api/automation/list');
  check('deleted rule is gone', !(r.json?.rules || []).some((x) => x.id === RID), r.json);
  r = await call('POST', '/api/automation/delete', { id: RID });
  check('delete of a missing rule is 404', r.status === 404 && r.json?.error === 'not_found', r.json);

  // dry-run matcher (pure logic; mirrored sim + mock)
  const atest = async (rl, ev) => (await call('POST', '/api/automation/test', { rule: rl, event: ev })).json;
  let t = await atest({ on: 'battery', if: { level: { lt: 20 } } }, { topic: 'battery', d: { level: 12 } });
  check('test: topic + numeric lt matches', t?.match === true && t.topic_match === true && t.if_match === true, t);
  t = await atest({ on: 'battery', if: { level: { lt: 20 } } }, { topic: 'battery', d: { level: 80 } });
  check('test: predicate fails -> no match', t?.match === false && t.topic_match === true && t.if_match === false, t);
  t = await atest({ on: 'presence.*' }, { topic: 'presence.alarm', d: {} });
  check('test: prefix topic match, no if fires always', t?.match === true, t);
  t = await atest({ on: 'presence.*' }, { topic: 'battery', d: {} });
  check('test: prefix topic mismatch', t?.match === false && t.topic_match === false, t);
  t = await atest({ on: 'net', if: { ssid: { substr: 'Home' }, connected: true } }, { topic: 'net', d: { ssid: 'HomeWifi', connected: true } });
  check('test: substr + bool eq match', t?.match === true, t);
  t = await atest({ on: 'net', if: { ssid: { substr: 'Home' } } }, { topic: 'net', d: { ssid: 'Cafe' } });
  check('test: substr mismatch', t?.match === false, t);
  t = await atest({ on: 'battery', if: { charging: false } }, { topic: 'battery', d: { charging: false } });
  check('test: scalar bool eq (false) matches', t?.match === true, t);
  t = await atest({ on: 'gnss.fix', if: { sats: { ge: 4 } } }, { topic: 'gnss.fix', d: { sats: 4 } });
  check('test: ge boundary matches', t?.match === true, t);
  t = await atest({ on: 'nfc.tag', if: { uid: { exists: true } } }, { topic: 'nfc.tag', d: { uid: '04ab' } });
  check('test: exists:true matches a present field', t?.match === true, t);
  t = await atest({ on: 'nfc.tag', if: { uid: { exists: true } } }, { topic: 'nfc.tag', d: {} });
  check('test: exists:true fails on an absent field', t?.match === false, t);
  t = await atest({ on: 'battery', if: { level: { ne: 100 } } }, { topic: 'battery', d: { level: 50 } });
  check('test: ne matches', t?.match === true, t);
  t = await atest({ on: 'battery', do: [{ notify: { title: 'x' } }, { term: 'ver' }] }, { topic: 'battery', d: {} });
  check('test: a match echoes the do action plan', t?.match === true && Array.isArray(t.actions) && t.actions.length === 2, t);
  r = await call('POST', '/api/automation/test', { event: { topic: 'x' } });
  check('test: a missing rule is 400', r.status === 400, r.json);
} else {
  console.log('automation: cap absent on this target — skipped');
}

// ---- P9 security tools (simulator/mock dev hooks drive deterministic hardware fakes) ----
if (DEV) {
  console.log('P9 security tools');
  // Start from a clean slate even if an earlier interrupted run left a tool active.
  for (const p of ['/api/sniffer/stop', '/api/airspace/stop', '/api/sentinel/stop', '/api/presence/stop', '/api/presence/csi/stop', '/api/evilportal/stop', '/api/deauthflood/stop', '/api/beaconspam/stop']) await call('POST', p, {});

  console.log('sniffer');
  r = await call('POST', '/api/sniffer/start', { channel: 0 });
  check('sniffer: invalid channel 400', r.status === 400 && r.json?.error === 'bad_request', r.json);
  r = await call('POST', '/api/sniffer/start', { channel: -1, max_bytes: 200 });
  check('sniffer starts on SD', r.status === 200 && r.json?.ok === true, r.json);
  r = await call('GET', '/api/sniffer');
  const capturePath = r.json?.file;
  check('sniffer reports active capture and path', r.json?.active === true && /^\/sd\/.*\.pcap$/.test(capturePath || ''), r.json);
  r = await call('POST', '/api/_dev/sniffer', { count: 3 });
  check('sniffer dev hook is reachable', r.status === 200, r.json);
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer stops at max_bytes with a useful error', r.json?.active === false && /size limit/i.test(r.json?.error || ''), r.json);
  check('sniffer max_bytes event', msgs.some(m => m.t === 'sniffer' && m.d?.active === false && m.d?.reason === 'max_bytes'), msgs.filter(m => m.t === 'sniffer').slice(-3));
  const capResp = await fetch(BASE + `/api/files/content?path=${q(capturePath)}`, { headers: { cookie } });
  const capBytes = Buffer.from(await capResp.arrayBuffer());
  check('PCAP file is readable', capResp.status === 200 && capBytes.length >= 24 + 16 + 13 + 36, { status: capResp.status, size: capBytes.length });
  check('PCAP global header and radiotap fields valid', capBytes.readUInt32LE(0) === 0xa1b2c3d4 && capBytes.readUInt32LE(20) === 127 &&
    capBytes[42] === 13 && capBytes[44] === 0x28 && capBytes.readUInt16LE(48) === 2412,
    capBytes.length >= 50 ? { magic: capBytes.readUInt32LE(0).toString(16), link: capBytes.readUInt32LE(20), rtLen: capBytes[42], present: capBytes[44], freq: capBytes.readUInt16LE(48) } : null);
  r = await call('POST', '/api/sniffer/stop', {});
  check('sniffer stop after auto-stop is a clean conflict', r.status === 409 && r.json?.error === 'conflict', r.json);

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'bogus' });
  check('sniffer rejects an unknown filter', r.status === 400 && r.json?.error === 'bad_request', r.json);
  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'beacons' });
  check('sniffer beacon filter starts', r.status === 200 && r.json?.ok === true, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'probe', count: 2 });
  await call('POST', '/api/_dev/sniffer', { kind: 'data', count: 1 });
  await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 3 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer filter saves only selected frame types', r.json?.filter === 'beacons' && r.json.packets === 3 && r.json.seen === 6, r.json);
  check('sniffer breaks down management and data counters', r.json.management === 5 && r.json.data === 1 && r.json.probes === 2 && r.json.beacons === 3, r.json);
  check('sniffer lists AP metadata', r.json.aps?.length === 1 && r.json.aps[0].ssid === 'TestNet' && r.json.aps[0].bssid === '02:00:00:00:00:01' && r.json.aps[0].beacons === 3, r.json.aps);
  await call('POST', '/api/sniffer/stop', {});

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'eapol' });
  check('sniffer EAPOL filter starts', r.status === 200, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 2 });
  for (const msg of [1, 2, 3, 4]) await call('POST', '/api/_dev/sniffer', { kind: 'eapol', msg, count: 1 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer EAPOL-only capture', r.json.filter === 'eapol' && r.json.packets === 4 && r.json.eapol === 4 && r.json.seen === 6, r.json);
  check('sniffer detects a complete four-way handshake', r.json.handshakes === 1, r.json);
  await call('POST', '/api/sniffer/stop', {});

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'probes' });
  check('sniffer probe filter starts', r.status === 200, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 1 });
  await call('POST', '/api/_dev/sniffer', { kind: 'probe', count: 4 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer probes-only capture', r.json.filter === 'probes' && r.json.packets === 4 && r.json.probes === 4 && r.json.seen === 5, r.json);
  await call('POST', '/api/sniffer/stop', {});

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'management' });
  check('sniffer management filter starts', r.status === 200, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'data', count: 1 });
  await call('POST', '/api/_dev/sniffer', { kind: 'deauth', count: 2 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer management-only capture', r.json.filter === 'management' && r.json.packets === 2 && r.json.deauth === 2 && r.json.seen === 3, r.json);
  await call('POST', '/api/sniffer/stop', {});

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'data' });
  check('sniffer data filter starts', r.status === 200, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 2 });
  await call('POST', '/api/_dev/sniffer', { kind: 'data', count: 3 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer data-only capture', r.json.filter === 'data' && r.json.packets === 3 && r.json.data === 3 && r.json.seen === 5, r.json);
  await call('POST', '/api/sniffer/stop', {});

  r = await call('POST', '/api/sniffer/start', { channel: 1, filter: 'all' });
  check('sniffer all-frame filter starts', r.status === 200, r.json);
  await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 1 });
  await call('POST', '/api/_dev/sniffer', { kind: 'data', count: 1 });
  await new Promise(x => setTimeout(x, 150));
  r = await call('GET', '/api/sniffer');
  check('sniffer all-frame capture', r.json.filter === 'all' && r.json.packets === 2 && r.json.seen === 2, r.json);
  await call('POST', '/api/sniffer/stop', {});

  console.log('airspace');
  r = await call('POST', '/api/airspace/start', {});
  check('airspace starts', r.status === 200, r.json);
  if (caps.includes('desktop.install')) {
    r = await call('POST', '/api/sniffer/start', { channel: 1 });
    check('radio owner rejects sniffer while Airspace is active', r.status === 503 && r.json?.error === 'busy' && /Airspace/.test(r.json?.message || ''), r.json);
  }
  r = await call('POST', '/api/_dev/airspace', { type: 'deauth_flood', detail: 'Lab flood', bssid: '02:00:00:00:00:01', rssi: -40 });
  check('airspace dev alert accepted', r.status === 200, r.json);
  r = await call('GET', '/api/airspace');
  check('airspace status uses documented counters', r.json?.active === true && r.json.deauth_floods === 1 && r.json.deauth_total >= 50 && typeof r.json.beacon_total === 'number', r.json);
  check('airspace alert event has detail', msgs.some(m => m.t === 'airspace' && m.d?.type === 'deauth_flood' && m.d?.detail === 'Lab flood'), msgs.filter(m => m.t === 'airspace').slice(-2));
  r = await call('POST', '/api/airspace/stop', {});
  check('airspace stops', r.status === 200, r.json);

  console.log('sentinel and nearby peers');
  await call('POST', '/api/sentinel/start', {});
  r = await call('POST', '/api/_dev/sentinel', { addr: '02:00:00:00:00:0a', kind: 'Find My', rssi: -55, age_s: 300, sightings: 4 });
  check('sentinel dev hook is reachable', r.status === 200, r.json);
  await new Promise(x => setTimeout(x, 200));
  r = await call('GET', '/api/sentinel');
  const tracked = r.json?.devices?.[0];
  check('sentinel reports tracker kind and persistence', r.json?.device_count === 1 && tracked?.kind === 'Find My' && tracked.sightings === 4 && tracked.stalking === true, tracked);
  check('sentinel persistent alert event', msgs.some(m => m.t === 'sentinel' && m.d?.type === 'stalking' && m.d?.kind === 'Find My'), msgs.filter(m => m.t === 'sentinel').slice(-2));
  await call('POST', '/api/sentinel/stop', {});
  // A scan in flight (3 s) still finishes after the stop and holds Bluetooth until then, as on
  // the watch: wait for it, so later sections start with Bluetooth free.
  for (let i = 0; i < 60 && (await call('GET', '/api/sentinel')).json?.scanning; i++) await new Promise(x => setTimeout(x, 100));
  if (caps.includes('presence.csi')) {
    console.log('CSI presence');
    r = await call('POST', '/api/presence/csi/start', { threshold: 2 });
    check('CSI presence validates threshold', r.status === 400 && r.json?.error === 'bad_request', r.json);
    r = await call('POST', '/api/presence/csi/start', { threshold: 0.35 });
    check('CSI presence starts calibration', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('CSI status is nested without breaking peers', r.json?.csi?.active === true && r.json.csi.calibrating === true && Array.isArray(r.json.peers), r.json);
    r = await call('POST', '/api/presence/alarm/arm', { exit_s: 5, duration_s: 10 });
    check('alarm cannot arm during calibration', r.status === 409, r.json);
    r = await call('POST', '/api/presence/faro/start', { channel: 1 });
    check('Faro transmitter and CSI sensing are mutually exclusive', r.status === 409, r.json);
    if (caps.includes('desktop.install')) {
      r = await call('POST', '/api/sniffer/start', { channel: 1 });
      check('CSI radio owner rejects sniffer', r.status === 503 && r.json?.error === 'busy' && /Presence/.test(r.json?.message || ''), r.json);
    }
    r = await call('POST', '/api/_dev/presence-csi', { pattern: 'invalid', count: 4 });
    check('CSI dev hook validates patterns', r.status === 400, r.json);
    r = await call('POST', '/api/_dev/presence-csi', { pattern: 'stable', count: 64 });
    check('CSI stable frames feed detector', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('CSI stable room finishes calibration clear', r.json?.csi?.calibrating === false && r.json.csi.present === false && r.json.csi.motion === false && r.json.csi.samples >= 64, r.json?.csi);
    check('CSI calibration event published', msgs.some(m => m.t === 'presence.csi' && m.d?.event === 'calibrated'), msgs.filter(m => m.t === 'presence.csi').slice(-3));
    r = await call('POST', '/api/_dev/presence-csi', { zone: 'invalid', count: 1 });
    check('CSI dev hook validates zone', r.status === 400, r.json);
    await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'stable', count: 64 });
    r = await call('GET', '/api/presence');
    let zones = Object.fromEntries((r.json?.csi?.zones || []).map(z => [z.id, z]));
    check('Faro link calibrates independently', zones.faro?.linked === true && zones.faro.calibrating === false && zones.faro.motion === false && zones.router?.motion === false, zones);
    check('Faro calibration event identifies zone', msgs.some(m => m.t === 'presence.csi' && m.d?.event === 'calibrated' && m.d?.zone === 'faro'), msgs.filter(m => m.t === 'presence.csi').slice(-4));
    await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'motion', count: 64 });
    r = await call('GET', '/api/presence');
    zones = Object.fromEntries((r.json?.csi?.zones || []).map(z => [z.id, z]));
    check('Faro motion does not move router zone', zones.faro?.motion === true && zones.faro.present === true && zones.router?.motion === false && zones.router?.present === false, zones);
    r = await call('POST', '/api/presence/alarm/arm', { exit_s: 0, duration_s: 10 });
    check('alarm validates timing settings', r.status === 400, r.json);
    r = await call('POST', '/api/presence/alarm/arm', { exit_s: 5, duration_s: 10 });
    check('alarm starts exit delay', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('alarm exposes arming state and settings', r.json?.alarm?.state === 'arming' && r.json.alarm.exit_s === 5 && r.json.alarm.duration_s === 10 && r.json.alarm.remaining_s <= 5, r.json?.alarm);
    await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 5000 });
    r = await call('GET', '/api/presence');
    check('alarm arms after exit delay with settle grace', r.json?.alarm?.state === 'armed', r.json?.alarm);
    await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 1600 });
    await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'motion', count: 64 });
    r = await call('GET', '/api/presence');
    check('Faro motion triggers correct alarm zone', r.json?.alarm?.state === 'triggered' && r.json.alarm.zone === 'faro' && r.json.alarm.triggers === 1, r.json?.alarm);
    check('alarm trigger event identifies zone', msgs.some(m => m.t === 'presence.alarm' && m.d?.event === 'triggered' && m.d?.zone === 'faro'), msgs.filter(m => m.t === 'presence.alarm').slice(-4));
    await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 10000 });
    r = await call('GET', '/api/presence');
    check('alarm siren timeout auto-disarms', r.json?.alarm?.state === 'off' && r.json.alarm.remaining_s === 0, r.json?.alarm);
    check('alarm timeout event published', msgs.some(m => m.t === 'presence.alarm' && m.d?.event === 'timeout'), msgs.filter(m => m.t === 'presence.alarm').slice(-4));
    await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'motion', count: 16 });
    await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'stable', count: 64 });
    r = await call('GET', '/api/presence');
    zones = Object.fromEntries((r.json?.csi?.zones || []).map(z => [z.id, z]));
    check('Faro presence hold is independent', zones.faro?.motion === false && zones.faro.present === true && zones.router?.present === false, zones);
    await call('POST', '/api/presence/alarm/arm', { exit_s: 5, duration_s: 10 });
    r = await call('POST', '/api/presence/alarm/disarm', {});
    check('manual alarm disarm succeeds', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('manual disarm clears alarm state', r.json?.alarm?.state === 'off', r.json?.alarm);
    r = await call('POST', '/api/_dev/presence-csi', { pattern: 'motion', count: 64 });
    check('CSI motion frames feed detector', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('CSI changing multipath detects motion and presence', r.json?.csi?.motion === true && r.json.csi.present === true && r.json.csi.score >= r.json.csi.threshold, r.json?.csi);
    check('CSI motion event includes score', msgs.some(m => m.t === 'presence.csi' && m.d?.event === 'motion' && m.d?.present === true && m.d?.score >= 0.35), msgs.filter(m => m.t === 'presence.csi').slice(-4));
    await call('POST', '/api/_dev/presence-csi', { pattern: 'stable', count: 64 });
    r = await call('GET', '/api/presence');
    check('CSI presence holds after motion stops', r.json?.csi?.motion === false && r.json.csi.present === true, r.json?.csi);
    await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 11000 });
    r = await call('GET', '/api/presence');
    check('CSI presence hold expires', r.json?.csi?.present === false && r.json.csi.state === 'clear', r.json?.csi);
    zones = Object.fromEntries((r.json?.csi?.zones || []).map(z => [z.id, z]));
    check('silent Faro link expires after TTL', zones.faro?.linked === false && zones.faro.state === 'absent', zones.faro);
    r = await call('POST', '/api/presence/csi/calibrate', {});
    check('CSI explicit recalibration resets state', r.status === 200, r.json);
    r = await call('GET', '/api/presence');
    check('CSI recalibration is visible', r.json?.csi?.calibrating === true && r.json.csi.present === false, r.json?.csi);
    await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 60500 });
    r = await call('GET', '/api/presence');
    const csiHistory = r.json?.csi?.history || [];
    check('CSI history ring stays bounded to 60 seconds', csiHistory.length === 120 && csiHistory.at(-1).t - csiHistory[0].t <= 59500, { count: csiHistory.length, first: csiHistory[0], last: csiHistory.at(-1) });
    r = await call('POST', '/api/presence/csi/calibrate', { zone: 'invalid' });
    check('CSI recalibration validates zone', r.status === 400, r.json);
    r = await call('POST', '/api/presence/csi/stop', {});
    check('CSI sensing stops', r.status === 200, r.json);
    r = await call('POST', '/api/presence/faro/start', { channel: 0 });
    check('Faro transmitter rejects channel zero', r.status === 400, r.json);
    r = await call('POST', '/api/presence/faro/start', { channel: 14 });
    check('Faro transmitter validates channel', r.status === 400, r.json);
    r = await call('POST', '/api/presence/faro/start', { channel: 1 });
    check('Faro transmitter starts', r.status === 200, r.json);
    await new Promise(x => setTimeout(x, 140));
    r = await call('GET', '/api/presence');
    check('Faro transmitter reports channel MAC and accepted frames', r.json?.faro?.active === true && r.json.faro.channel === 1 && /^([0-9a-f]{2}:){5}[0-9a-f]{2}$/.test(r.json.faro.mac) && r.json.faro.sent >= 1, r.json?.faro);
    await call('POST', '/api/presence/faro/stop', {});
    r = await call('GET', '/api/presence');
    check('Faro transmitter stops', r.json?.faro?.active === false, r.json?.faro);
  }
  console.log('nearby peers');
  await call('POST', '/api/presence/start', {});
  r = await call('POST', '/api/_dev/presence', { mac: '02:00:00:00:00:0b', name: 'Lab Watch', rssi: -51 });
  if (caps.includes('desktop.install')) check('presence dev hook is reachable', r.status === 200, r.json);
  else {
    // The mock uses the same hook; this is a normal capability check, not an alternate implementation.
    check('presence dev hook is reachable', r.status === 200, r.json);
  }
  r = await call('GET', '/api/presence');
  check('nearby peers include arrival history', r.json?.peers?.[0]?.name === 'Lab Watch' && r.json.peers[0].present === true && r.json.history?.some(x => x.event === 'appeared'), r.json);
  check('presence event identifies peer', msgs.some(m => m.t === 'presence' && m.d?.event === 'appeared' && m.d?.mac === '02:00:00:00:00:0b'), msgs.filter(m => m.t === 'presence').slice(-2));
  await call('POST', '/api/presence/stop', {});

  console.log('FIDO2');
  await call('POST', '/api/_dev/fido2', { available: false });
  r = await call('POST', '/api/fido2/register', { rp: 'example.com', user: 'alice' });
  check('FIDO2 unavailable never fakes registration', r.status === 503 && r.json?.error === 'fido_unavailable', r.json);
  await call('POST', '/api/_dev/fido2', { available: true, reset: true });
  r = await call('POST', '/api/fido2/register', { rp: '', user: '' });
  check('FIDO2 validates relying party and user', r.status === 400, r.json);
  r = await call('POST', '/api/fido2/register', { rp: 'example.com', user: 'alice' });
  check('FIDO2 simulator registers when transport enabled', r.status === 200, r.json);
  r = await call('POST', '/api/fido2/authenticate', { rp: 'other.example' });
  check('FIDO2 unknown relying party 404', r.status === 404, r.json);
  r = await call('POST', '/api/fido2/authenticate', { rp: 'example.com' });
  check('FIDO2 simulator authenticates known RP', r.status === 200, r.json);
  r = await call('GET', '/api/fido2/credentials');
  check('FIDO2 credential list has stable index', r.json?.credentials?.[0]?.index === 0 && r.json.credentials[0].rp === 'example.com', r.json);
  r = await call('POST', '/api/fido2/remove', { index: 0 });
  check('FIDO2 credential removal works', r.status === 200, r.json);
  await call('POST', '/api/_dev/fido2', { available: false });

  console.log('evil portal');
  const portalDir = '/sd/data/evilportal/portals';
  const portalLab = portalDir + '/p9-api-lab.html', portalBad = portalDir + '/p9-api-bad.html', portalUnsafe = portalDir + '/p9-api-unsafe.html', portalClone = portalDir + '/cloned.html';
  await call('DELETE', `/api/files?path=${q(portalLab)}`);
  await call('DELETE', `/api/files?path=${q(portalBad)}`);
  await call('DELETE', `/api/files?path=${q(portalUnsafe)}`);
  await call('DELETE', `/api/files?path=${q(portalClone)}`);
  const customHtml = '<!doctype html><html><head><title>Lab custom</title></head><body><h1>SD-TEMPLATE-MARKER</h1><form method="post" action="/login"><input name="username"><input type="password" name="password"><button>Connect</button></form></body></html>';
  r = await call('PUT', `/api/files/content?path=${q(portalLab)}`, customHtml, { raw: true });
  check('custom portal HTML uploads to fixed SD folder', r.status === 200, r.json);
  await call('PUT', `/api/files/content?path=${q(portalBad)}`, '<html><script>alert(1)</script></html>', { raw: true });
  await call('PUT', `/api/files/content?path=${q(portalUnsafe)}`, customHtml + '<form method="post" action="//evil.example/login"><input name="username"><input name="password"></form>', { raw: true });
  r = await call('PUT', `/api/files/content?path=${q(portalDir + '/../escape.html')}`, customHtml, { raw: true });
  check('portal template path traversal fails closed', r.status === 400, r.json);
  r = await call('POST', '/api/evilportal/templates/reload', {});
  check('portal reload accepts valid template and reports malformed file', r.status === 200 && r.json?.count >= 1 && r.json?.rejected >= 2, r.json);
  r = await call('GET', '/api/evilportal');
  check('protocol-relative external form fails closed', !r.json?.templates?.some(t => t.name === 'p9-api-unsafe'), r.json?.templates);
  const customTemplate = r.json?.templates?.find(t => t.builtin === false && t.name === 'p9-api-lab');
  check('SD template catalog survives reload with stable custom ID', customTemplate?.id >= 100 && r.json?.templateError, r.json?.templates);
  r = await call('POST', '/api/evilportal/start', { ssid: 'Custom Lab', templateId: customTemplate?.id, authorized: true });
  check('custom SD template starts', r.status === 200, r.json);
  r = await call('GET', '/template-check');
  check('captive route serves selected SD HTML', r.status === 200 && /SD-TEMPLATE-MARKER/.test(r.text), r.text.slice(0, 100));
  await call('POST', '/api/evilportal/stop', {});

  r = await call('POST', '/api/evilportal/start', { ssid: 'Lab AP', templateId: 0 });
  check('portal requires explicit authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
  r = await call('POST', '/api/evilportal/start', { ssid: 'Lab AP', gateway: 'not-an-ip', authorized: true });
  check('portal rejects invalid gateway', r.status === 400 && /IPv4/i.test(r.json?.message || ''), r.json);
  const quotedSsid = 'Lab "AP" \\ test';
  r = await call('POST', '/api/evilportal/start', { ssid: quotedSsid, templateId: 0, authorized: true });
  check('portal accepts numeric template and escapes SSID JSON', r.status === 200 && r.json?.ssid === quotedSsid, r.json || r.text);
  r = await call('POST', '/api/evilportal/start', { ssid: 'second', authorized: true });
  check('portal second start conflicts', r.status === 409, r.json);
  r = await fetch(BASE + '/login', { method: 'POST', headers: { 'content-type': 'application/x-www-form-urlencoded' }, body: 'username=alice&password=secret' });
  const captiveText = await r.text();
  check('captive login works without operator session', r.status === 200 && /Connected/.test(captiveText), { status: r.status, body: captiveText.slice(0, 80) });
  r = await call('GET', '/api/evilportal/captures');
  check('captured password hidden by default', r.json?.captures?.some(c => c.username === 'alice' && c.password === '******'), r.json);
  r = await call('PUT', '/api/evilportal/settings', { pwdMode: 1 });
  check('portal redaction setting applies', r.status === 200, r.json);
  r = await call('GET', '/api/evilportal/captures');
  check('masked capture preserves only first and last character', r.json?.captures?.some(c => c.username === 'alice' && c.password === 's****t'), r.json);
  r = await call('PUT', '/api/evilportal/settings', { verify: true });
  check('PSK verification setting is available', r.status === 200, r.json);
  r = await call('POST', '/api/evilportal/clone', { ssid: 'Open AP' });
  check('page cloning requires explicit authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
  await call('POST', '/api/evilportal/clear', {});
  r = await call('GET', '/api/evilportal/captures');
  check('portal captures clear', r.json?.captures?.length === 0, r.json);
  await call('POST', '/api/evilportal/stop', {});

  r = await call('POST', '/api/evilportal/clone', { ssid: 'Open Lab AP', authorized: true });
  check('safe page cloning starts asynchronously', r.status === 202 && r.json?.cloning === true, r.json);
  if (DEV) {
    r = await call('POST', '/api/_dev/evilportal', { action: 'clone', ok: true });
    check('simulator completes authorized page clone', r.status === 200, r.json);
    r = await call('GET', '/api/evilportal');
    check('clone saves bounded SD template and reloads catalog', r.json?.cloning === false && r.json?.cloneName === 'cloned.html' && r.json?.cloneBytes > 0 && r.json?.templates?.some(t => t.name === 'cloned'), r.json);
  } else {
    r = await call('GET', '/api/evilportal');
    check('watch clone exposes in-progress state', r.status === 200 && r.json?.cloning === true, r.json);
    await call('POST', '/api/evilportal/stop', {});
  }
  if (DEV) {
    await call('POST', '/api/evilportal/clone', { ssid: 'Unsafe Lab AP', authorized: true });
    r = await call('POST', '/api/_dev/evilportal', { action: 'clone', ok: false });
    check('clone failure injection completes without success', r.status === 200, r.json);
    r = await call('GET', '/api/evilportal');
    check('failed clone remains explicit and cancellable', r.json?.cloning === false && /failed/i.test(r.json?.error || ''), r.json);
  }

  await call('PUT', '/api/evilportal/settings', { pwdMode: 2, verify: true });
  r = await call('POST', '/api/evilportal/start-twin', { ssid: 'WPA2 Lab', bssid: '02:00:00:00:00:60', channel: 6, coherent: true, authorized: true });
  check('coherent twin requires known lab PSK', r.status === 400 && /PSK/.test(r.json?.message || ''), r.json);
  r = await call('POST', '/api/evilportal/start-twin', { ssid: 'WPA2 Lab', bssid: '02:00:00:00:00:60', channel: 6, coherent: true, psk: 'lab-password', authorized: true });
  check('WPA2-coherent twin starts with supplied lab PSK', r.status === 200, r.json);
  r = await call('GET', '/api/evilportal');
  check('twin status reports coherent security', r.json?.active === true && r.json?.coherent === true, r.json);
  if (DEV) {
    await call('POST', '/api/_dev/evilportal', { action: 'creds', username: 'good', password: 'lab-password' });
    let verification = null;
    for (let i = 0; i < 20; i++) {
      await new Promise(x => setTimeout(x, 100));
      verification = (await call('GET', '/api/evilportal/captures')).json?.captures?.at(-1)?.verification;
      if (verification === 'checking') break;
    }
    check('captured PSK enters verification queue', verification === 'checking', verification);
    await call('POST', '/api/_dev/evilportal', { action: 'verify', valid: true });
    await call('POST', '/api/_dev/evilportal', { action: 'creds', username: 'bad', password: 'wrong-password' });
    for (let i = 0; i < 20; i++) {
      await new Promise(x => setTimeout(x, 100));
      verification = (await call('GET', '/api/evilportal/captures')).json?.captures?.at(-1)?.verification;
      if (verification === 'checking') break;
    }
    await call('POST', '/api/_dev/evilportal', { action: 'verify', valid: false });
    r = await call('GET', '/api/evilportal/captures');
    check('per-capture PSK results distinguish valid and invalid', r.json?.captures?.[0]?.verification === 'valid' && r.json?.captures?.[1]?.verification === 'invalid' && r.json.captures.every(c => c.password === '******'), r.json);
    r = await call('GET', '/api/evilportal');
    check('PSK verification counters agree with capture results', r.json?.settings?.verifiedOk === 1 && r.json?.settings?.verifiedBad === 1, r.json?.settings);
  }
  await call('POST', '/api/evilportal/clear', {});
  await call('POST', '/api/evilportal/stop', {});

  r = await call('POST', '/api/evilportal/karma-scan', { seconds: 1 });
  check('probe discovery requires explicit authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
  r = await call('POST', '/api/evilportal/karma-scan', { seconds: 0, authorized: true });
  check('probe discovery validates duration', r.status === 400, r.json);
  r = await call('POST', '/api/evilportal/karma-scan', { seconds: 10, authorized: true });
  check('passive probe discovery starts asynchronously', r.status === 202 && r.json?.scanning === true, r.json);
  if (DEV) {
    await call('POST', '/api/_dev/evilportal', { action: 'probe', ssid: 'Lab Hidden', mac: '02:00:00:00:00:21', hits: 2, rssi: -48, channel: 6 });
    await call('POST', '/api/_dev/evilportal', { action: 'probe', ssid: 'Lab Hidden', mac: '02:00:00:00:00:22', hits: 1, rssi: -51, channel: 6 });
    r = await call('GET', '/api/evilportal/karma');
    check('probe results aggregate hits and unique clients', r.json?.probes?.[0]?.ssid === 'Lab Hidden' && r.json.probes[0].hits === 3 && r.json.probes[0].clients === 2 && r.json.probes[0].channel === 6, r.json);
    r = await call('POST', '/api/evilportal/start-karma', { ssid: 'Lab Hidden', templateId: 0, authorized: true });
    check('KARMA core starts selected discovered SSID', r.status === 200 && r.json?.mode === 'karma' && r.json?.ssid === 'Lab Hidden', r.json);
    r = await call('GET', '/api/evilportal');
    check('KARMA active state exposes mode and SSID', r.json?.active === true && r.json?.mode === 2 && r.json?.ssid === 'Lab Hidden' && r.json?.karmaScanning === false, r.json);
    await call('POST', '/api/evilportal/stop', {});
    r = await call('POST', '/api/_dev/evilportal', { action: 'probe', ssid: 'Outside Scan' });
    check('probe injection refused after discovery stops', r.status === 409, r.json);
  } else {
    r = await call('GET', '/api/evilportal/karma');
    check('watch probe discovery exposes scanning state', r.status === 200 && r.json?.scanning === true, r.json);
    r = await call('POST', '/api/evilportal/stop', {});
    check('watch probe discovery stops cleanly', r.status === 200, r.json);
  }
  await call('DELETE', `/api/files?path=${q(portalLab)}`);
  await call('DELETE', `/api/files?path=${q(portalBad)}`);
  await call('DELETE', `/api/files?path=${q(portalUnsafe)}`);
  await call('DELETE', `/api/files?path=${q(portalClone)}`);
  await call('POST', '/api/evilportal/templates/reload', {});

  console.log('deauth flood');
  r = await call('POST', '/api/deauthflood/scan', {});
  check('deauth scan is asynchronous 202', r.status === 202, r.json);
  let targets = null;
  for (let i = 0; i < 30; i++) {
    await new Promise(x => setTimeout(x, 200));
    targets = (await call('GET', '/api/deauthflood/targets')).json;
    if (!targets?.scanning) break;
  }
  check('deauth target scan completes with usable APs', targets?.scanning === false && targets.targets?.length > 0 && targets.targets[0].bssid, targets);
  r = await call('POST', '/api/deauthflood/start', { bssid: targets.targets[0].bssid, channel: targets.targets[0].channel });
  check('deauth requires authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
  r = await call('POST', '/api/deauthflood/start', { bssid: targets.targets[0].bssid, channel: 14, authorized: true });
  check('deauth validates channel', r.status === 400, r.json);
  r = await call('POST', '/api/deauthflood/start', { bssid: targets.targets[0].bssid, channel: targets.targets[0].channel, rate: 10, authorized: true });
  check('deauth starts with selected target', r.status === 200, r.json);
  r = await call('GET', '/api/deauthflood');
  check('deauth status uses camelCase contract and packet rate', r.json?.active === true && r.json.targetBssid === targets.targets[0].bssid && r.json.ratePps === 10, r.json);
  await call('POST', '/api/deauthflood/stop', {});

  if (DEV) {
    const normalTarget = targets.targets.find(t => t.channel >= 1 && t.channel <= 13 && !t.auth.includes('wpa3'));
    const pmfTarget = targets.targets.find(t => t.channel >= 1 && t.channel <= 13 && t.auth.includes('wpa3'));
    const campaignTargets = [normalTarget.bssid, pmfTarget.bssid];
    r = await call('POST', '/api/deauthflood/campaign/start', { targets: campaignTargets, frames: 2, rate: 100 });
    check('deauth campaign requires authorization for every target', r.status === 400 && r.json?.error === 'authorization_required', r.json);
    r = await call('POST', '/api/deauthflood/campaign/start', { targets: [campaignTargets[0], campaignTargets[0]], frames: 2, rate: 100, authorized: true });
    check('deauth campaign rejects duplicate targets', r.status === 400, r.json);
    r = await call('POST', '/api/deauthflood/campaign/start', { targets: campaignTargets, frames: 10000, rate: 1, authorized: true });
    check('multi-target deauth campaign starts', r.status === 200 && r.json?.active === true, r.json);
    await call('POST', '/api/_dev/deauthflood', { action: 'fail-target' });
    r = await call('GET', '/api/deauthflood');
    check('failed target skips independently with health counters', r.json?.progress?.[0]?.state === 'error' && r.json.progress[0].failed === 1 && r.json.progress[1].state === 'running' && r.json.txErrors === 1, r.json);
    await call('POST', '/api/deauthflood/stop', {});
    r = await call('POST', '/api/deauthflood/campaign/start', { targets: campaignTargets, frames: 2, rate: 100, authorized: true });
    let campaign = null;
    for (let i = 0; i < 100; i++) {
      await new Promise(x => setTimeout(x, 100));
      campaign = (await call('GET', '/api/deauthflood')).json;
      if (!campaign?.active) break;
    }
    check('all deauth targets finish independently', campaign?.campaign?.completed === 2 && campaign.progress?.[0]?.state === 'done' && campaign.progress[0].accepted === 2 && campaign.progress[1].accepted === 2, campaign);
    check('PMF target reports limited outcome not guaranteed disconnect', campaign?.progress?.[1]?.state === 'pmf_limited' && campaign.progress[1].pmfLimited === true, campaign?.progress?.[1]);
    check('deauth aggregate and per-target counters agree', campaign?.sent === campaign.progress.reduce((n, t) => n + t.accepted, 0) && campaign.txErrors === campaign.progress.reduce((n, t) => n + t.failed, 0), campaign);
    check('deauth completion reports reconnect metrics', campaign?.reconnect?.reconnected === true && campaign.reconnect.attempts >= 1 && campaign.reconnect.elapsedMs >= 0, campaign?.reconnect);
  }

  console.log('beacon spam');
  r = await call('PUT', '/api/beaconspam/ssids', '["ok","bad\\q"]', { raw: true });
  check('beacon custom JSON parser rejects bad escapes', r.status === 400, r.json);
  r = await call('PUT', '/api/beaconspam/ssids', ['Lab"Net', 'Test\\u0041']);
  check('beacon custom list accepts escaped SSIDs', r.status === 200 && r.json?.count === 2, r.json);
  r = await call('POST', '/api/beaconspam/start', { mode: 'custom', channel: 1 });
  check('beacon requires authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
  r = await call('POST', '/api/beaconspam/start', { mode: 'custom', channel: 1, authorized: true });
  check('beacon custom mode starts', r.status === 200, r.json);
  r = await call('GET', '/api/beaconspam');
  check('beacon reports custom mode, SSID count and errors', r.json?.active === true && r.json.mode === 2 && r.json.ssids === 2 && r.json.customSsids?.[0] === 'Lab"Net' && typeof r.json.txErrors === 'number', r.json);
  await call('POST', '/api/beaconspam/stop', {});
  if (DEV) {
    r = await call('POST', '/api/beaconspam/campaign/start', { mode: 'custom', channel: 1, framesPerSsid: 2 });
    check('beacon campaign requires explicit authorization', r.status === 400 && r.json?.error === 'authorization_required', r.json);
    r = await call('POST', '/api/beaconspam/campaign/start', { mode: 'generated', prefix: 'Lab', count: 65, channel: 1, framesPerSsid: 2, authorized: true });
    check('beacon campaign enforces bounded 64-SSID progress', r.status === 400, r.json);
    r = await call('POST', '/api/beaconspam/campaign/start', { mode: 'custom', channel: 1, framesPerSsid: 10000, authorized: true });
    check('custom beacon campaign starts with per-SSID goals', r.status === 200 && r.json?.active === true, r.json);
    await call('POST', '/api/_dev/beaconspam', { action: 'fail-target' });
    r = await call('GET', '/api/beaconspam');
    check('failed beacon SSID skips independently', r.json?.progress?.[0]?.state === 'error' && r.json.progress[0].failed === 1 && r.json.progress[1].state === 'running' && r.json.txErrors === 1, r.json);
    await call('POST', '/api/beaconspam/stop', {});
    r = await call('POST', '/api/beaconspam/campaign/start', { mode: 'custom', channel: 1, framesPerSsid: 2, authorized: true });
    let campaign = null;
    for (let i = 0; i < 100; i++) {
      await new Promise(x => setTimeout(x, 100));
      campaign = (await call('GET', '/api/beaconspam')).json;
      if (!campaign?.active) break;
    }
    check('beacon campaign completes every custom SSID', campaign?.campaign?.completed === 2 && campaign.progress?.every(t => t.state === 'done' && t.accepted === 2), campaign);
    check('beacon aggregate and per-SSID counters agree', campaign?.beacons === campaign.progress.reduce((n, t) => n + t.accepted, 0) && campaign.txErrors === campaign.progress.reduce((n, t) => n + t.failed, 0), campaign);
    check('beacon completion reports reconnect metrics', campaign?.reconnect?.reconnected === true && campaign.reconnect.attempts >= 1 && campaign.reconnect.elapsedMs >= 0, campaign?.reconnect);
  }
  await call('POST', '/api/_dev/fido2', { available: false });
}

// ---- one desktop at a time ----
const ws2 = new WebSocket(wsUrl, { headers: { cookie } });
await new Promise((done) => { ws2.onopen = done; ws2.onerror = done; setTimeout(done, 3000); });
await new Promise((x) => setTimeout(x, 300));
check('a second desktop takes the seat (seat.lost)', msgs.some((m) => m.t === 'seat.lost'), msgs.map((m) => m.t));
ws.close(); ws2.close();

// ---- app lifecycle (simulator dev hooks: open an app as a tap does; back is the /api/input swipe) ----
// The launcher takes the app's resources (its description's `resources`) before it opens and gives them back in
// menu_show(); RAM is logged at both ends. The mock has no watch apps, so it skips this section.
const waitFor = async (read, ok, ms = 3000) => {
  let v;
  for (const end = Date.now() + ms; Date.now() < end; await new Promise((x) => setTimeout(x, 100))) {
    v = await read();
    if (ok(v)) break;
  }
  return v;
};
const lifecycle = () => call('GET', '/api/_dev/resources').then((x) => x.json);
// Back, as on the watch: a left-to-right swipe, once the app's open slide has finished (a swipe
// during the slide doesn't count). Returns the lifecycle state after it.
const closeApp = async () => {
  let s;
  for (let attempt = 0; attempt < 3; attempt++) {
    await new Promise((x) => setTimeout(x, 400));
    await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
    s = await waitFor(lifecycle, (j) => j?.app === '', 1500);
    if (s?.app === '') break;
  }
  return s;
};
if (DEV && (await call('GET', '/api/_dev/resources')).status === 200) {
  console.log('app lifecycle');
  r = await call('GET', '/api/_dev/resources');
  check('no app open: nothing held', r.json?.app === '' && Array.isArray(r.json.held) && r.json.held.length === 0 &&
    r.json.holders && typeof r.json.holders === 'object' &&
    Object.entries(r.json.holders).every(([part, n]) => n === 0 || part === 'LoRa radio'), r.json);   // the desktop keeps that one after its first request
  const wifiGate = r.json?.gates?.['Wi-Fi'];
  check('Wi-Fi gate runs, wanted by the Wi-Fi switch and the web desktop, hushed by nothing',
    wifiGate?.running === true && wifiGate.wanted === 2 && wifiGate.required === 0 && wifiGate.hushes === 0 &&
    r.json.wifi_switch === true, r.json);
  // The user's Wi-Fi switch (the quick-settings tile) is a saved want: off gives back only its
  // own want (the web desktop's keeps Wi-Fi running here), on takes it again; both are saved.
  const switchFile = async () => (await call('GET', `/api/files/content?path=${q('/flash/config/wifi_switch.json')}`)).text || '';
  r = await call('POST', '/api/_dev/wifi-switch', {});
  check('the Wi-Fi switch hook needs on', r.status === 400 && r.json?.error === 'bad_request', r.json);
  r = await call('POST', '/api/_dev/wifi-switch', { on: false });
  check('Wi-Fi switch off: its want given back, the web desktop keeps Wi-Fi running',
    r.json?.wifi_switch === false && r.json.gates?.['Wi-Fi']?.wanted === 1 && r.json.gates['Wi-Fi'].running === true, r.json);
  check('...saved for the next boot', /"on":false/.test(await switchFile()), await switchFile());
  r = await call('POST', '/api/_dev/wifi-switch', { on: true });
  check('Wi-Fi switch on: wanted again', r.json?.wifi_switch === true && r.json.gates?.['Wi-Fi']?.wanted === 2, r.json);
  check('...saved on', /"on":true/.test(await switchFile()), await switchFile());
  r = await call('POST', '/api/_dev/launch', { name: 'No Such App' });
  check('launch of an unknown app: 404', r.status === 404 && r.json?.error === 'not_found', r.json);
  r = await call('POST', '/api/_dev/refuse', {});
  check('refuse needs a resource name', r.status === 400 && r.json?.error === 'bad_request', r.json);
  r = await call('POST', '/api/_dev/launch', { name: 'Timer' });
  check('a light app opens holding nothing', r.json?.app === 'Timer' && r.json.held?.length === 0, r.json);
  let s = await closeApp();
  check('back closes it', s?.app === '' && s.held?.length === 0, s);
  const lines = ((await call('GET', '/api/logs')).json?.lines || []).map((l) => l.text);
  check('internal RAM logged at open and close',
    lines.some((t) => /^open 'Timer': free_internal=\d+ largest_internal=\d+$/.test(t)) &&
    lines.some((t) => /^close 'Timer': free_internal=\d+ \([+-]\d+ since open\) largest_internal=\d+$/.test(t)),
    lines.slice(-6));

  // An app also opens by its id, and by a name it had in older firmware; what comes back is its name.
  for (const name of ['ble-scan', 'BLE Scan']) {
    r = await call('POST', '/api/_dev/launch', { name });
    check(`${name} opens the BLE Scanner`, r.status === 200 && r.json?.app === 'BLE Scanner', r.json);
    s = await closeApp();
    check('...and back closes it', s?.app === '', s);
  }
  r = await call('POST', '/api/_dev/launch', { name: 'watch-face-editor' });
  check('an app that is not in the list cannot be opened by id', r.status === 404, r.json);

  // The colour of an app comes from the category in its description, in the open app and in the
  // list. Read from the screen, with a style that colours categories.
  const pixelsOf = async (rgb) => {
    const wanted = ((rgb >> 8) & 0xf800) | ((rgb >> 5) & 0x07e0) | ((rgb >> 3) & 0x1f);
    const screen = Buffer.from(await (await fetch(`${BASE}/api/screen?format=rgb565`, { headers: { cookie } })).arrayBuffer());
    let count = 0;
    for (let i = 0; i + 1 < screen.length; i += 2) if (screen.readUInt16LE(i) === wanted) count++;
    return count;
  };
  const CATEGORY_COLOURS = { Bluetooth: 0x5b6cff, Sensors: 0x9bd43b, Clock: 0xffc24b, Tools: 0x8a93a6 };
  const styleBefore = (await call('GET', '/api/settings')).json?.ui_style;
  await call('PATCH', '/api/settings', { ui_style: 1 });
  const shown = {};
  for (const [id, category] of [['ble-scan', 'Bluetooth'], ['motion-sensor', 'Sensors'], ['alarm', 'Clock'], ['i2c-scan', 'Tools']]) {
    await call('POST', '/api/_dev/launch', { name: id });
    await sleep(900);
    shown[category] = await pixelsOf(CATEGORY_COLOURS[category]);
    check(`${id} opens in the colour of ${category}`, shown[category] > 100, shown);
    await closeApp();
    await sleep(600);
  }
  await call('POST', '/api/input', { type: 'swipe', x: 251, y: 380, x2: 251, y2: 40 });     // the face -> the list
  await sleep(900);
  const listed = {};
  for (let scroll = 0; scroll < 8; scroll++) {
    for (const [category, colour] of Object.entries(CATEGORY_COLOURS)) listed[category] = Math.max(listed[category] || 0, await pixelsOf(colour));
    await call('POST', '/api/input', { type: 'swipe', x: 251, y: 330, x2: 251, y2: 180 });
    await sleep(700);
  }
  check('...and the list shows those categories in the same colours', Object.values(listed).every((n) => n > 100), listed);
  await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });      // back to the face
  await sleep(900);
  await call('PATCH', '/api/settings', { ui_style: styleBefore });

  // The app contract, on an app only the simulator has: back closes a sub-page before the app, the
  // app may handle back itself, and it is destroyed before its page goes and its resources return.
  const sample = async (action) => (await (action ? call('POST', '/api/_dev/sample', { action }) : call('GET', '/api/_dev/sample'))).json?.trace?.join(', ');
  const swipeBack = async () => {
    await sleep(500);
    await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
    await sleep(900);
    return sample();
  };
  const opened = 'resource taken, build';
  const closed = 'destroyed, page gone, resource back';
  const closedTrace = `${opened}, callback done, callback done, ${closed}`;    // its button is tapped twice
  let trace = await sample('open');
  check('sample app: resources, then build', trace === opened, trace);
  await sample('page');
  trace = await swipeBack();
  check('back closes the sub-page, not the app', trace === opened, trace);
  trace = await swipeBack();
  check('back handled inside keeps the app open', trace === `${opened}, back handled`, trace);
  trace = await swipeBack();
  check('the next back destroys the app, then its page, then gives its resources back',
    trace === `${opened}, back handled, back, destroyed, page gone, resource back`, trace);
  s = await lifecycle();
  check('...and holds nothing', s?.app === '' && s.held?.length === 0, s);
  await sample('open');
  await sample('close');
  trace = await waitFor(sample, (t) => t?.endsWith('resource back'));
  check('closed twice from its own button: once, and only after the callback has returned',
    trace === closedTrace, trace);

  // Rule 5 of the closing specification: it closes the same way from every state, and leaves no
  // timer, work or resource behind.
  const sampleState = async () => (await call('GET', '/api/_dev/sample')).json;
  const settled = async (timers) => {
    const j = await waitFor(sampleState, (x) => x?.trace?.at(-1) === 'resource back' && x.work === 'closed' && x.timers <= timers);
    return { ok: j?.trace?.join(', ') === closedTrace && j.work === 'closed' && j.timers <= timers, j };
  };
  await sleep(1500);
  const timersBefore = (await sampleState()).timers;
  for (const [state, actions, work] of [['just opened', [], 'idle'], ['busy', ['work'], 'busy'],
    ['on a sub-page', ['page'], 'idle'], ['after an error', ['fail'], 'failed'],
    ['busy on a sub-page', ['work', 'page'], 'busy']]) {
    await sample('open');
    for (const action of actions) await sample(action);
    const before = await waitFor(sampleState, (x) => x?.work === work);
    await sample('close');
    const after = await settled(timersBefore);
    check(`sample app closes properly ${state}`, before?.work === work && after.ok, { before, after: after.j, timersBefore });
  }
  // The page lets go of the focus while the app is still there: its callback gets a pointer to the app.
  await sample('open');
  await sample('field');
  await sample('close');
  trace = await waitFor(sample, (t) => t?.endsWith('resource back'));
  check('sample app closed while its text field has the focus hears of it before it is destroyed',
    trace === `${opened}, callback done, callback done, field left, ${closed}`, trace);

  // The whole screen without a title bar: the shell makes that page too, so back works as on any other.
  trace = await sample('open_whole_screen');
  check('sample app opens on the whole screen', trace === opened, trace);
  trace = await swipeBack();
  check('back handled inside keeps a whole-screen app open', trace === `${opened}, back handled`, trace);
  await sample('page');
  trace = await swipeBack();
  check('back closes the sub-page of a whole-screen app, not the app', trace === `${opened}, back handled`, trace);
  trace = await swipeBack();
  check('the next back closes the whole-screen app', trace === `${opened}, back handled, back, ${closed}`, trace);
  s = await sampleState();
  check('...and leaves no widget or timer behind', s?.on_tile === 0 && s.timers <= timersBefore, { s, timersBefore });
  trace = await sample('open_without_memory');
  check('sample app without memory for its widgets is closed like any other', trace === `${opened}, destroyed, page gone, resource back`, trace);
  s = await sampleState();
  check('...and leaves nothing behind', s?.work === 'closed' && s.timers <= timersBefore && (await lifecycle())?.app === '', { s, timersBefore });
  await sleep(500);

  const freeRam = async () => (await call('GET', '/api/memory')).json?.free;
  const freeBefore = await freeRam();
  let rounds = 0, blocksAfterOne;
  for (; rounds < 20; rounds++) {
    await sample('open');
    await sample('work');
    await sample('close');
    const { ok, j } = await settled(timersBefore);
    if (!ok || j.blocks !== 0) break;
    if (rounds === 0) blocksAfterOne = await blocksAtRest(lifecycle, sleep);
  }
  s = await lifecycle();
  const freeAfter = await freeRam();
  const blocksAfter = await blocksAtRest(lifecycle, sleep);
  check('sample app opened and closed 20 times leaves nothing behind',
    rounds === 20 && s?.app === '' && s.held?.length === 0 && freeAfter === freeBefore, { rounds, s, freeBefore, freeAfter });
  check('...and no more in LVGL than after the first time', Number.isInteger(blocksAfterOne) && blocksAfter <= blocksAfterOne,
    { blocksAfterOne, blocksAfter });
  await testAppMemory({ call, check, waitFor });
  await testParts({ call, check, waitFor, closeApp, download, folder: `${T}-parts` });
  await testPauses({ call, check, waitFor, closeApp });

  // Bluetooth: BLE Scan holds it while open, the launcher gives it back after the app's cleanup.
  // The split coexistence policy: Wi-Fi pauses while a Bluetooth watch app is open (the gate is
  // hushed in Bluetooth's name), and the desktop is told why before its link goes down (the
  // simulator's link stays up, so the suite can watch).
  const wifiOf = (j) => j?.gates?.['Wi-Fi'];
  const logLines = async () => ((await call('GET', '/api/logs')).json?.lines || []).map((l) => l.text);
  const seatMsgs = [];
  const seat = new WebSocket(wsUrl, { headers: { cookie } });
  seat.onmessage = (e) => { try { seatMsgs.push(JSON.parse(e.data)); } catch {} };
  await new Promise((done) => { seat.onopen = done; seat.onerror = done; setTimeout(done, 3000); });
  r = await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
  check('BLE Scanner opens holding Bluetooth',
    r.json?.app === 'BLE Scanner' && r.json.held?.includes('Bluetooth') && r.json.holders?.Bluetooth === 1, r.json);
  check('Wi-Fi pauses while it is open: the gate is hushed by Bluetooth, the wants wait',
    wifiOf(r.json)?.running === false && wifiOf(r.json).hushes === 1 && wifiOf(r.json).wanted === 2, r.json?.gates);
  let pausing = null;
  for (const end = Date.now() + 2000; !pausing && Date.now() < end; await sleep(100)) pausing = seatMsgs.find((m) => m.t === 'system.wifi.pausing');
  check('the desktop is told why: system.wifi.pausing {by, app}',
    pausing?.d?.by === 'Bluetooth' && pausing.d.app === 'BLE Scanner', seatMsgs.map((m) => m.t));
  seat.close();
  s = await closeApp();
  check('closing BLE Scanner gives Bluetooth back', s?.app === '' && s.holders?.Bluetooth === 0, s);
  check('...and Wi-Fi comes back', wifiOf(s)?.running === true && wifiOf(s).hushes === 0, s?.gates);
  let wifiLog = await logLines();
  check('the pause and the return are logged',
    wifiLog.includes("wifi: paused for 'BLE Scanner' (Bluetooth)") && wifiLog.includes("wifi: back after 'BLE Scanner'"),
    wifiLog.slice(-6));
  // Refused: the app doesn't open, says why, and the next tap works.
  await call('POST', '/api/_dev/refuse', { resource: 'Bluetooth' });
  r = await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
  check('Bluetooth refused: BLE Scanner does not open', r.json?.app === '' && r.json.holders?.Bluetooth === 0, r.json);
  check('...and Wi-Fi is back at once (the pause is rolled back)',
    wifiOf(r.json)?.running === true && wifiOf(r.json).hushes === 0, r.json?.gates);
  const refusals = ((await call('GET', '/api/logs')).json?.lines || []).map((l) => l.text);
  check('the refusal is logged with its reason',
    refusals.includes("refused 'BLE Scanner': Bluetooth refused (simulator test)."), refusals.slice(-4));
  await new Promise((x) => setTimeout(x, 400));
  await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });   // closes the notice
  await new Promise((x) => setTimeout(x, 600));
  r = await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
  check('after a refusal the next launch opens it', r.json?.app === 'BLE Scanner' && r.json.holders?.Bluetooth === 1, r.json);
  s = await closeApp();
  check('and closing gives Bluetooth back again', s?.app === '' && s.holders?.Bluetooth === 0, s);
  if (caps.includes('ble.scan')) {
    // The web desktop's BLE scan holds the stack only while it scans (it keeps Wi-Fi: both radios),
    // and is refused while the watch's BLE Scanner scans the same radio.
    await call('POST', '/api/ble/scan', { seconds: 2 });
    s = await waitFor(lifecycle, (j) => j?.holders?.Bluetooth === 1, 1500);
    check('a web BLE scan holds Bluetooth while it scans', s?.app === '' && s.holders?.Bluetooth === 1, s);
    check('...and keeps Wi-Fi up (the desktop needs both radios)', wifiOf(s)?.running === true && wifiOf(s).hushes === 0, s?.gates);
    s = await waitFor(lifecycle, (j) => j?.holders?.Bluetooth === 0, 6000);
    check('and gives it back when the scan ends', s?.holders?.Bluetooth === 0, s);
    await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
    r = await call('POST', '/api/ble/scan', { seconds: 1 });
    check('web BLE scan: 503 busy while the watch\'s BLE Scanner is open',
      r.status === 503 && r.json?.error === 'busy' && r.json.app === 'BLE Scanner', r.json);
    s = await closeApp();
    check('BLE Scanner closed again', s?.app === '' && s.holders?.Bluetooth === 0, s);
  }
  // A web Wi-Fi tool holds the radio: a Bluetooth app is refused rather than cut it off.
  if (caps.includes('wifi.sniffer')) {
    r = await call('POST', '/api/sniffer/start', { channel: 1 });
    check('the web Sniffer holds the radio', r.status === 200, r.json);
    r = await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
    check('BLE Scanner refused while the Sniffer runs, and Wi-Fi keeps running',
      r.json?.app === '' && r.json.holders?.Bluetooth === 0 && wifiOf(r.json)?.running === true && wifiOf(r.json).hushes === 0, r.json);
    wifiLog = await logLines();
    check('the refusal names the tool to stop', wifiLog.includes("refused 'BLE Scanner': Stop Wi-Fi Sniffer first."), wifiLog.slice(-3));
    await new Promise((x) => setTimeout(x, 400));
    await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });   // closes the notice
    await new Promise((x) => setTimeout(x, 600));
    await call('POST', '/api/sniffer/stop', {});
    r = await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
    check('once the Sniffer stops, BLE Scanner opens and Wi-Fi pauses',
      r.json?.app === 'BLE Scanner' && r.json.holders?.Bluetooth === 1 && wifiOf(r.json)?.hushes === 1, r.json);
    s = await closeApp();
    check('...and closes with Wi-Fi back', s?.app === '' && wifiOf(s)?.running === true && wifiOf(s).hushes === 0, s);
  }
  // Sentinel on the watch is a Bluetooth watch app too.
  r = await call('POST', '/api/_dev/launch', { name: 'Sentinel' });
  check('Sentinel opens holding Bluetooth, Wi-Fi paused',
    r.json?.app === 'Sentinel' && r.json.holders?.Bluetooth === 1 && wifiOf(r.json)?.hushes === 1, r.json);
  s = await closeApp();
  check('closing Sentinel gives Bluetooth back', s?.app === '' && s.holders?.Bluetooth === 0 && wifiOf(s)?.hushes === 0, s);

  // Wi-Fi watch apps require Wi-Fi while open (wifi_app_resources): it runs, nothing pauses it.
  for (const [name, held] of [['WiFi', 'Paused services,Wi-Fi'], ['WiFi Sniffer', 'Wi-Fi']]) {
    r = await call('POST', '/api/_dev/launch', { name });
    check(`${name} opens requiring Wi-Fi`,
      r.json?.app === name && r.json.held?.join() === held && wifiOf(r.json)?.required === 1 && wifiOf(r.json).running === true, r.json);
    s = await closeApp();
    check(`closing ${name} gives the requirement back`, s?.app === '' && wifiOf(s)?.required === 0 && wifiOf(s).running === true, s);
  }

  await testWifiApps({ call, check, waitFor, closeApp });

  // NFC: NFC and NFC Card hold the NFC front-end while open, the web reader while it scans. One
  // owner at a time, and the watch wins: an NFC app opening stops the desktop's scan. The last
  // holder's release stops the front-end and powers it off (logged before the app's close line).
  if (caps.includes('nfc')) {
    const logText = async () => ((await call('GET', '/api/logs')).json?.lines || []).map((l) => l.text);
    r = await call('POST', '/api/_dev/launch', { name: 'NFC' });
    check('NFC opens holding the NFC front-end',
      r.json?.app === 'NFC' && r.json.held?.join() === 'NFC' && r.json.holders?.NFC === 1, r.json);
    r = await call('POST', '/api/nfc/scan', { seconds: 10 });
    check('web NFC refused while the NFC app is open', r.status === 503 && r.json?.error === 'busy' && r.json.app === 'NFC', r.json);
    s = await closeApp();
    check('back gives NFC back', s?.app === '' && s.held?.length === 0 && s.holders?.NFC === 0, s);
    let log = await logText();
    const opened = log.findLastIndex((t) => t.startsWith("open 'NFC':"));
    const off = log.findLastIndex((t) => t === 'NFC stopped and powered off');
    const closed = log.findLastIndex((t) => t.startsWith("close 'NFC':"));
    check('closing NFC stops the front-end and powers it off', opened >= 0 && opened < off && off < closed, log.slice(-4));
    r = await call('POST', '/api/nfc/scan', { seconds: 10 });
    check('web NFC reads once the app has closed', r.status === 200 && r.json?.ok === true, r.json);
    s = await lifecycle();
    check('the web reader holds NFC while it scans', s?.app === '' && s.held?.length === 0 && s.holders?.NFC === 1, s);
    r = await call('POST', '/api/_dev/nfc', { uid: '04:6c:1f:00:aa:bb:cc', text: 'lifecycle' });
    check('...and reads a tag', r.json?.read === true, r.json);
    r = await call('POST', '/api/_dev/launch', { name: 'NFC Card' });
    check('NFC Card opens while the desktop scans: the watch wins',
      r.json?.app === 'NFC Card' && r.json.held?.join() === 'NFC' && r.json.holders?.NFC === 1, r.json);
    r = await call('GET', '/api/nfc');
    check('...and the desktop scan has stopped', r.json?.scanning === false, r.json);
    s = await closeApp();
    check('back from NFC Card gives NFC back', s?.app === '' && s.holders?.NFC === 0, s);

    // Refused: the app does not open and says why (a pop-up, closed by a tap); the web scan
    // answers 503 busy with the reason.
    await call('POST', '/api/_dev/refuse', { resource: 'NFC' });
    r = await call('POST', '/api/_dev/launch', { name: 'NFC' });
    check('a refused NFC app does not open', r.json?.app === '' && r.json.held?.length === 0 && r.json.holders?.NFC === 0, r.json);
    log = await logText();
    check('the refusal is logged', log.includes("refused 'NFC': NFC refused (simulator test)."), log.slice(-3));
    await call('POST', '/api/input', { type: 'tap', x: 251, y: 205 });
    await call('POST', '/api/_dev/refuse', { resource: 'NFC' });
    r = await call('POST', '/api/nfc/scan', { seconds: 10 });
    check('a refused NFC: web scan answers 503 with the reason',
      r.status === 503 && r.json?.error === 'busy' && r.json.message === 'NFC refused (simulator test).', r.json);
    s = await lifecycle();
    r = await call('GET', '/api/nfc');
    check('...and holds nothing', s?.holders?.NFC === 0 && r.json?.scanning === false, { s, nfc: r.json });
  }
} else if (DEV) {
  console.log('app lifecycle: /api/_dev/resources absent (mock) — skipped');
}

// ---- SD log persistence (web_log_sd.cpp): the console log is mirrored to <sd>/log/session.log
// once a second so it survives a crash reboot (the GET /api/logs ring is RAM-only). Firmware/sim
// only — the mock has no SD log, so it is gated on the simulator dev hooks being present.
if (DEV && (await call('GET', '/api/_dev/resources')).status === 200) {
  console.log('sd log');
  const sdLog = async () => (await call('GET', `/api/files/content?path=${q('/sd/log/session.log')}`)).text || '';
  const got = await waitFor(sdLog, (t) => /\d+ {2}\S/.test(t), 4000);
  check('console log is mirrored to the SD card (survives a crash reboot)', /\d+ {2}\S/.test(got), got.slice(0, 160));
}

// ---- network link (simulator dev hook): Wi-Fi pauses without stopping the web server ----
// web_server_link_down() takes only the network side down (on the watch also mDNS and the access
// point): automation keeps firing, the paired browsers and the PIN stay, and up brings it back.
// The mock has no network link: the probe (no down_ms) is a 400 in the simulator, a 404 there.
const reachable = async () => { try { return (await fetch(`${BASE}/api/caps`)).ok; } catch { return false; } };
if (DEV && (await call('POST', '/api/_dev/network', {})).status === 400) {
  console.log('network link');
  const LINK_RULE = 'selftest-linkdown', LINK_NOTE = 'rule fired while the link was down';
  const rules = caps.includes('automation');
  if (rules) {
    await call('POST', '/api/automation/delete', { id: LINK_RULE });
    await call('POST', '/api/automation/save',
      { id: LINK_RULE, enabled: true, on: 'automation.selftest.linkdown', do: [{ notify: { title: LINK_NOTE } }] });
  }
  const pinBefore = (await call('GET', '/api/_dev/pin')).json?.pin;
  const logMark = (await call('GET', '/api/logs')).json?.next ?? 0;
  const desk = new WebSocket(wsUrl, { headers: { cookie } });
  const deskOpen = await new Promise((done) => { desk.onopen = () => done(true); desk.onerror = () => done(false); setTimeout(() => done(false), 3000); });
  const deskClosed = new Promise((done) => { desk.onclose = () => done(true); setTimeout(() => done(false), 4000); });
  r = await call('POST', '/api/_dev/network', { down_ms: 1500, emit: 'automation.selftest.linkdown' });
  check('network link: the hook takes it down', r.status === 200 && r.json?.ok === true, r.json);
  check('network link down: the desktop socket closes', deskOpen && await deskClosed, { deskOpen });
  check('network link down: the server is off the network', !(await reachable()));
  let back = false;
  for (const end = Date.now() + 8000; !back && Date.now() < end; await sleep(100)) back = await reachable();
  check('network link up: the server answers again', back);
  r = await call('GET', '/api/auth');
  check('network link up: the browser is still paired', r.json?.paired === true, r.json);
  const pinAfter = (await call('GET', '/api/_dev/pin')).json?.pin;
  check('network link up: the PIN is unchanged', !!pinBefore && pinAfter === pinBefore, { pinBefore, pinAfter });
  const again = new WebSocket(wsUrl, { headers: { cookie } });
  const hello = await new Promise((done) => {
    again.onmessage = (e) => { try { done(JSON.parse(e.data).t === 'hello'); } catch { done(false); } };
    again.onerror = () => done(false);
    setTimeout(() => done(false), 3000);
  });
  again.close();
  check('network link up: the desktop reconnects without a PIN', hello);
  if (rules) {
    const lines = ((await call('GET', `/api/logs?after=${logMark}`)).json?.lines || []).map((l) => l.text);
    const down = lines.indexOf('[web] network link down'), up = lines.indexOf('[web] network link up');
    const fired = lines.indexOf(`[web] notification: ${LINK_NOTE}`);
    check('automation fires while the link is down', down >= 0 && down < fired && fired < up, lines.slice(-8));
    await call('POST', '/api/automation/delete', { id: LINK_RULE });
  }
  await testServerStop({ base: BASE, cookie, call, check, folder: `${T}-stop` });
  await testQuietApp({ base: BASE, cookie, call, check, waitFor, folder: `${T}-quiet` });
} else if (DEV) {
  console.log('network link: /api/_dev/network absent (mock) — skipped');
}

// ---- SD removal (mock only) ----
if (args.includes('--dev-pin') && ROOT === '/sd') {
  console.log('sd removal (mock)');
  await call('POST', '/api/_dev/sd', { present: false });
  r = await call('GET', `/api/files?path=${q('/sd')}`);
  check('no card: 503 sd_missing', r.status === 503 && r.json?.error === 'sd_missing', r.json);
  r = await call('GET', `/api/files?path=${q('/flash')}`);
  check('flash still works without a card', r.status === 200, r.status);
  await call('POST', '/api/_dev/sd', { present: true });
  r = await call('GET', '/api/sd');
  check('card back', r.json?.mounted === true, r.json);
}

// ---- pairing window (simulator and mock: the hook stands in for leaving the watch's Web page)
if (DEV) {
  console.log('pairing window');
  await call('POST', '/api/_dev/pairing', { open: false });
  r = await call('POST', '/api/auth/pair', { pin: PIN });
  check('pairing closed: 403 pairing_closed', r.status === 403 && r.json?.error === 'pairing_closed', r.json);
  const again = (await call('GET', '/api/_dev/pin')).json?.pin;
  check('reopening pairing makes a new PIN', again && again !== PIN, { before: PIN, after: again });
}

r = await call('POST', '/api/auth/logout', {});
check('logout', r.status === 200 && r.json?.revoked === 1, r.json);
r = await call('GET', '/api/settings');
check('logged out: 401', r.status === 401, r.status);

console.log(`\n${passed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
