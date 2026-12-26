#!/usr/bin/env node
// Clicks through the web desktop in headless Chrome against the mock watch (web_mock_device.mjs --dev)
// or the simulator: pairing, Files (open a folder, preview, rename, new folder, upload, delete, live
// refresh), Settings (brightness), SD removal, the rescue page installing a desktop, and the phone layout.
//
// Usage: node web_ui_test.mjs [--url http://localhost:5620] [--png-dir <dir>]
// Needs Node 22+ and Google Chrome, and a server with the /api/_dev hooks (mock or simulator).
// It creates and removes /sd/ui-test on the server.
// Not in run_checks.sh: needs the mock watch or a simulator, and Google Chrome.

import { spawn } from 'node:child_process';
import { mkdtempSync, readFileSync, existsSync, rmSync, writeFileSync, readdirSync, statSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { dirname } from 'node:path';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { testMemoryPanel } from './web_ui_test_memory.mjs';

const args = process.argv.slice(2);
const opt = (n, d) => { const i = args.indexOf(n); return i >= 0 ? args[i + 1] : d; };
const BASE = opt('--url', 'http://localhost:5620').replace(/\/$/, '');
const SHOTS = opt('--png-dir');
const CHROME = ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/usr/bin/google-chrome', '/usr/bin/chromium']
  .find((p) => existsSync(p));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let passed = 0, failed = 0;
const check = (name, ok, detail) => {
  if (ok) { passed++; console.log(`  ok    ${name}`); }
  else { failed++; console.log(`  FAIL  ${name}${detail !== undefined ? `  -> ${JSON.stringify(detail)}` : ''}`); }
};

// ---- wait for the server (the simulator takes a few seconds to start)
for (let i = 0; ; i++) {
  try { if ((await fetch(`${BASE}/api/caps`)).ok) break; } catch {}
  if (i >= 60) { console.log(`no server at ${BASE}`); process.exit(2); }
  await sleep(500);
}

// ---- a session for direct API calls (seeding and outside changes)
const pin = (await (await fetch(`${BASE}/api/_dev/pin`)).json()).pin;
const pr = await fetch(`${BASE}/api/auth/pair`, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ pin }) });
const cookie = (pr.headers.get('set-cookie') || '').split(';')[0];
const call = (method, path, body, raw) => fetch(BASE + path, {
  method, headers: { cookie, ...(raw ? {} : { 'content-type': 'application/json' }) }, body: raw ? body : body && JSON.stringify(body),
});
await call('POST', '/api/_dev/sd', { present: true });
await call('DELETE', '/api/files?path=%2Fsd%2Fui-test&recursive=1');
await call('PUT', '/api/files/content?path=%2Fsd%2Fui-test%2Fnotes%2Ftodo.txt', 'Shopping: milk, bread', true);
await call('PUT', '/api/files/content?path=%2Fsd%2Fui-test%2Fsettings.json', '{"a":1,"b":[1,2]}', true);

// ---- Chrome
const profile = mkdtempSync(join(tmpdir(), 'web-ui-test-'));
const chrome = spawn(CHROME, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run',
  '--window-size=1280,800', 'about:blank'], { stdio: 'ignore' });
let wsUrl;
for (let i = 0; i < 300 && !wsUrl; i++) {
  await sleep(100);
  try {
    const [port, path] = readFileSync(join(profile, 'DevToolsActivePort'), 'utf8').split('\n');
    if (port && path) wsUrl = `ws://127.0.0.1:${port}${path}`;
  } catch {}
}
if (!wsUrl) { chrome.kill(); console.log('Chrome did not start'); process.exit(2); }
const ws = new WebSocket(wsUrl);
await new Promise((r) => { ws.onopen = r; });
let id = 0;
const pending = new Map();
const errors = [];
ws.onmessage = (e) => {
  const m = JSON.parse(e.data);
  if (m.id && pending.has(m.id)) { pending.get(m.id)(m); pending.delete(m.id); }
  else if (m.method === 'Runtime.exceptionThrown') errors.push(m.params.exceptionDetails.exception?.description?.split('\n')[0]);
  else if (m.method === 'Runtime.consoleAPICalled' && m.params.type === 'error') errors.push(m.params.args.map((a) => a.value ?? a.description).join(' '));
};
const send = (method, params = {}, sessionId) => new Promise((r) => { const i = ++id; pending.set(i, r); ws.send(JSON.stringify({ id: i, method, params, sessionId })); });
const { result: { targetId } } = await send('Target.createTarget', { url: 'about:blank' });
const { result: { sessionId } } = await send('Target.attachToTarget', { targetId, flatten: true });
const S = (m, p) => send(m, p, sessionId);
await S('Runtime.enable');
await S('Page.enable');

const js = async (expr) => {
  const r = await S('Runtime.evaluate', { expression: `(async () => { ${expr} })()`, awaitPromise: true, returnByValue: true });
  if (r.result?.exceptionDetails) throw new Error(r.result.exceptionDetails.exception?.description || 'eval failed');
  return r.result?.result?.value;
};
const waitFor = async (expr, ms = 4000) => {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    try { if (await js(`return !!(${expr});`)) return true; } catch {}
    await sleep(100);
  }
  return false;
};
// Clicks what `find` finds in the page, once it is there and not disabled: an app is drawn after its page has loaded, and
// its buttons wait for the answer to the click before. `first` runs in the page in the same breath, so nothing is drawn
// anew between filling in a form and sending it.
const clickWhenThere = async (find, name, first = '', ms = 4000) => {
  for (const end = Date.now() + ms; ; await sleep(100)) {
    const missing = await js(`
      const there = ${find};
      if (!there || there.disabled) return there ? 'stayed disabled' : 'never appeared';
      ${first}
      ${find}.click();`);
    if (!missing) return;
    if (Date.now() > end) throw new Error(`cannot click ${name}: it ${missing} within ${ms / 1000} s`);
  }
};
// The last answer of the watch: asks until it is `right`, for as long as a click may take to reach the watch.
const askUntil = async (ask, right, ms = 4000) => {
  for (const end = Date.now() + ms; ; await sleep(100)) {
    const answer = await ask();
    if (right(answer) || Date.now() > end) return answer;
  }
};
const quoted = (text) => JSON.stringify(text);
const click = (sel, text, first) => (text
  ? clickWhenThere(`$t(${quoted(sel)}, ${quoted(text)})`, `${sel} with the text ${quoted(text)}`, first)
  : clickWhenThere(`document.querySelector(${quoted(sel)})`, sel, first));
const clickRow = (file, sel) => (sel                        // a file or folder in Files, or a button of its row
  ? clickWhenThere(`$row(${quoted(file)})?.querySelector(${quoted(sel)})`, `${sel} in the row of ${file}`)
  : clickWhenThere(`$row(${quoted(file)})`, `the row of ${file}`));
const shot = async (name) => {
  if (!SHOTS) return;
  const r = await S('Page.captureScreenshot', { format: 'png' });
  writeFileSync(join(SHOTS, `${name}.png`), Buffer.from(r.result.data, 'base64'));
};
// Helpers that run in the page.
const PAGE = `
  window.$t = (sel, text) => [...document.querySelectorAll(sel)].find((e) => e.textContent.trim() === text);
  window.$row = (name) => [...document.querySelectorAll('.frow:not(.head)')].find((r) => r.querySelector('.fname')?.textContent === name);
  window.$type = (el, v) => { el.value = v; el.dispatchEvent(new Event('input', { bubbles: true })); };
`;
const go = async (hash = '') => {
  await S('Page.navigate', { url: `${BASE}/${hash}` });
  await sleep(150);
  await S('Page.reload', { ignoreCache: true });
  await waitFor('document.readyState === "complete"');
  await js(PAGE);
};

const hadDesktop = (await call('GET', '/api/files/content?path=%2Fsd%2Fweb%2Fmanifest.json')).ok;
const hadData = (await call('GET', '/api/files?path=%2Fsd%2Fdata')).ok;
const made = [];          // files the P4 checks leave on the card, removed at the end
try {
  console.log(`web desktop UI test: ${BASE}`);

  // ---- rescue page: install a freshly built desktop through it
  console.log('rescue');
  const buildDir = mkdtempSync(join(tmpdir(), 'web-build-'));
  const tool = join(dirname(fileURLToPath(import.meta.url)), 'web_build.py');
  execFileSync('python3', [tool, '--out', join(buildDir, 'web')]);
  execFileSync('python3', [tool, '--zip', join(buildDir, 'zip')]);
  const files = [];
  const walk = (d, rel) => {
    for (const n of readdirSync(d)) {
      const p = join(d, n), r = rel ? `${rel}/${n}` : n;
      if (statSync(p).isDirectory()) walk(p, r); else files.push({ path: r, b64: readFileSync(p).toString('base64') });
    }
  };
  walk(join(buildDir, 'web'), '');
  const built = JSON.parse(readFileSync(join(buildDir, 'web', 'manifest.json'), 'utf8'));
  const zipName = readdirSync(join(buildDir, 'zip'))[0];
  const zipB64 = readFileSync(join(buildDir, 'zip', zipName)).toString('base64');
  // The same ZIP as Finder makes it: everything inside a folder, plus __MACOSX junk.
  const wrapped = join(buildDir, 'wrapped.zip');
  execFileSync('python3', ['-c', `
import zipfile, sys
src, dst = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(src) as a, zipfile.ZipFile(dst, 'w', zipfile.ZIP_DEFLATED) as b:
    for i in a.infolist():
        b.writestr('twatch-sd/' + i.filename, a.read(i))
    b.writestr('__MACOSX/twatch-sd/._README.txt', b'junk')
`, join(buildDir, 'zip', zipName), wrapped]);
  const wrappedB64 = readFileSync(wrapped).toString('base64');
  rmSync(buildDir, { recursive: true, force: true });
  const blob = (b64) => `new Blob([Uint8Array.from(atob(${JSON.stringify(b64)}), (c) => c.charCodeAt(0))])`;

  await go('rescue');
  check('rescue page asks for the PIN', await waitFor('!document.getElementById("pair").hidden'));
  await click('#pairBtn', '', `document.getElementById('pin').value = ${JSON.stringify(pin)};`);
  check('rescue page pairs and shows the installer', await waitFor('!document.getElementById("install").hidden && !document.getElementById("pickBtn").disabled'));

  const watchInstalls = (await (await fetch(`${BASE}/api/caps`)).json()).caps.includes('desktop.install');
  if (watchInstalls) {
    check('rescue page offers the watch\'s own installer', await waitFor('!document.getElementById("auto").hidden && /Download and install \\d/.test(document.getElementById("dlBtn").textContent)', 5000));
  }
  let installed = await js(`return await window.installZip(${blob(zipB64)});`);
  check(`install from the SD starter ZIP (${zipName})`, installed === built.version, installed);
  const onCard = await (await call('GET', '/api/files/content?path=%2Fsd%2Fweb%2Fmanifest.json')).json().catch(() => null);
  check('desktop is on the card with every file listed', onCard && Object.keys(onCard.files || {}).length === Object.keys(built.files).length, onCard);
  const dataDirs = (await (await call('GET', '/api/files?path=%2Fsd%2Fdata')).json().catch(() => ({}))).entries?.map((e) => e.name) || [];
  check('the ZIP made the data folders', ['gnss', 'ir', 'lora', 'recordings'].every((d) => dataDirs.includes(d)), dataDirs);
  installed = await js(`return await window.installZip(${blob(wrappedB64)});`);
  check('install from a ZIP wrapped in a folder (Finder)', installed === built.version, installed);
  installed = await js(`
    const files = ${JSON.stringify(files)}.map((f) => ({ path: f.path,
      file: new Blob([Uint8Array.from(atob(f.b64), (c) => c.charCodeAt(0))]) }));
    return await window.installDesktop(files);`);
  check('update over an installed desktop from a folder', installed === built.version, installed);
  const notZip = await js(`try { await window.installZip(new Blob(['hello'])); return 'no error'; } catch (e) { return e.message; }`);
  check('a file that is not a ZIP is refused clearly', /not a ZIP/.test(notZip), notZip);
  const left = await call('GET', '/api/files?path=%2Fsd%2Fweb.new');
  check('no web.new left behind', left.status === 404, left.status);
  // Log this browser out again, so the desktop's own pairing is tested next.
  await js(`await fetch('/api/auth/logout', { method: 'POST', headers: { 'content-type': 'application/json' }, body: '{}' });`);


  // ---- pairing
  console.log('pairing');
  await go();
  check('pairing screen shows', await waitFor('document.querySelectorAll(".pin input").length === 6'));
  await shot('1-pairing');
  await js(`document.querySelectorAll('.pin input').forEach((b) => $type(b, '9'));`);
  check('wrong PIN is refused', await waitFor('document.querySelector(".pair-error")?.textContent.includes("Wrong PIN")'));
  const digits = [...pin];
  await js(`const b = document.querySelectorAll('.pin input'); ${JSON.stringify(digits)}.forEach((d, i) => $type(b[i], d));`);
  check('right PIN opens the installed desktop', await waitFor('document.querySelector(".launcher .tile")'));
  check('status bar shows the battery', await waitFor('/\\d+%/.test(document.querySelector(".bar").textContent)'));
  check('event stream connected', await waitFor('document.querySelector(".link-dot.on")'));
  await shot('2-desktop');

  // ---- OS shell (P8): launchpad search, dock, window chrome, system menu, tray
  console.log('os shell');
  check('launchpad shows the app grid', await waitFor('document.querySelectorAll(".launcher .tile").length >= 3 && !document.querySelector(".launcher").classList.contains("hidden")'));
  await js(`$type(document.querySelector('.lp-search'), 'set');`);
  check('search narrows the launchpad to Settings', await waitFor('(() => { const v = [...document.querySelectorAll(".launcher .tile")].filter((t) => !t.classList.contains("hidden")); return v.length === 1 && v[0].dataset.id === "settings"; })()'));
  await js(`$type(document.querySelector('.lp-search'), 'zzzz');`);
  check('a search with no matches shows the empty note', await waitFor('!document.querySelector(".lp-empty").classList.contains("hidden")'));
  await js(`$type(document.querySelector('.lp-search'), '');`);
  await click('.launcher .tile[data-id=settings]');
  check('clicking a launchpad icon opens the app', await waitFor('document.querySelector(".win .settings")'));
  check('settings shows an Appearance section', await waitFor('(() => [...document.querySelectorAll(".settings section h3")].some((e) => e.textContent === "Appearance"))()'));
  check('Appearance has Theme + UI style selects', await waitFor('document.querySelector(".srow[data-setting=theme] select") && document.querySelector(".srow[data-setting=ui-style] select")'));
  check('the dock lists the running app', await waitFor('$t(".dock-task .lbl", "Settings")'));
  check('the launchpad hides while a window is open', await waitFor('document.querySelector(".launcher").classList.contains("hidden")'));
  await click('.win .win-min');
  check('minimize hides the window', await waitFor('document.querySelector(".win").classList.contains("min")'));
  check('the launchpad returns when nothing is open', await waitFor('!document.querySelector(".launcher").classList.contains("hidden")'));
  check('the dock marks the app minimized', await waitFor('document.querySelector(".dock-task").classList.contains("min")'));
  await click('.dock-task');
  check('clicking the dock restores and focuses the window', await waitFor('!document.querySelector(".win").classList.contains("min") && document.querySelector(".dock-task").classList.contains("active")'));
  await click('.win .win-max');
  check('maximize fills the desktop', await waitFor('document.querySelector(".win").classList.contains("max")'));
  await click('.win .win-max');
  check('maximize toggles back', await waitFor('!document.querySelector(".win").classList.contains("max")'));
  await click('.win .close');
  await waitFor('!document.querySelector(".win")');
  await click('.statuses');
  check('the system menu opens with battery detail', await waitFor('document.querySelector(".sysmenu") && /\\d+%/.test(document.querySelector(".sysmenu").textContent)'));
  await click('.statuses');
  check('the system menu closes', await waitFor('!document.querySelector(".sysmenu")'));
  await click('.tray-btn');
  check('the notifications tray opens', await waitFor('document.querySelector(".tray-panel")'));
  await click('.tray-btn');
  check('the notifications tray closes', await waitFor('!document.querySelector(".tray-panel")'));
  await shot('2b-os-shell');

  // Global search (P8.1): files open in their app; settings open at the matching control.
  await js(`$type(document.querySelector('.lp-search'), 'todo');`);
  check('global search finds a file on the SD card', await waitFor('document.querySelector(\'.lp-result[data-kind=file][data-path="/sd/ui-test/notes/todo.txt"]\')', 8000));
  await click('.lp-result[data-kind=file][data-path="/sd/ui-test/notes/todo.txt"]');
  check('a file search result opens its preview', await waitFor('document.querySelector(".dialog h2")?.textContent === "todo.txt" && document.querySelector(".dialog pre")?.textContent.includes("Shopping: milk")'));
  await click('.dialog .btn', 'Close');
  await click('.win .close');
  await js(`$type(document.querySelector('.lp-search'), 'brightness');`);
  check('global search finds a setting', await waitFor('document.querySelector(\'.lp-result[data-kind=setting][data-id=brightness]\')'));
  await click('.lp-result[data-kind=setting][data-id=brightness]');
  check('a setting search result opens and highlights its control', await waitFor('document.querySelector(\'.srow[data-setting=brightness].search-hit input[type=range]\')'));
  await click('.win .close');

  // ---- terminal
  console.log('terminal');
  await go('#app=terminal');
  check('Terminal opens from the URL', await waitFor('document.querySelector(".win .term input")'));
  check('Terminal shows the working-directory prompt', await waitFor('document.querySelector(".win .term").textContent.includes("/sd $")'));
  const termType = (cmd) => js(`const i=document.querySelector('.win .term input'); i.value=${JSON.stringify(cmd)}; i.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter',bubbles:true}));`);
  await termType('help');
  check('help lists commands', await waitFor('document.querySelector(".win .term").textContent.includes("working directory")'));
  await termType('ls');
  check('ls lists the SD card', await waitFor('document.querySelector(".win .term").textContent.includes("web/")'));
  await termType('cd web');
  check('cd changes the prompt', await waitFor('document.querySelector(".win .term").textContent.includes("/sd/web $")'));
  await termType('nope');
  check('unknown command is reported', await waitFor('document.querySelector(".win .term").textContent.includes("command not found")'));
  await termType('clear');
  check('clear empties the console', await waitFor('!document.querySelector(".win .term").textContent.includes("working directory")'));
  await click('.win .close');

  // ---- scripts
  console.log('scripts');
  await go('#app=scripts');
  check('Scripts opens from the URL', await waitFor('document.querySelector(".win textarea[aria-label=\\"Script source\\"]")'));
  await js(`$type(document.querySelector('.win textarea[aria-label="Script source"]'), 'for n in 1 2 3; do echo row-$n; done');`);
  await click('.win button', 'Run');
  check('Run shows the script output', await waitFor('document.querySelector(".win .scr-out").textContent.includes("row-3")'));
  await js(`$type(document.querySelector('.win textarea[aria-label="Script source"]'), 'if true; then echo hi');`);
  await click('.win button', 'Run');
  check('a parse error is shown in the output', await waitFor('document.querySelector(".win .scr-out").textContent.includes("script: if:")'));
  await click('.win .close');

  // ---- files
  console.log('files');
  await go('#app=files');
  check('Files opens from the URL', await waitFor('document.querySelector(".win .frow")'));
  // per-app help: the ? in the window title bar shows the shared blurb from /help.txt
  await click('.win .win-help');
  check('per-app help shows the blurb', await waitFor(`document.querySelector('.dialog .help-blurb')?.textContent.includes('Browse, upload')`));
  await click('.dialog .btn', 'Close');
  await clickRow('ui-test');
  check('open a folder', await waitFor('$row("notes") && $row("settings.json")'));
  await clickRow('settings.json');
  check('preview pretty-prints JSON', await waitFor('document.querySelector(".dialog pre")?.textContent.includes(\'"b": [\')'));
  await click('.dialog .btn', 'Close');
  await clickRow('notes');
  await waitFor('$row("todo.txt")');
  await clickRow('todo.txt', '[title="Rename"]');
  await waitFor('document.querySelector(".dialog input")');
  await click('.dialog .btn', 'Rename', `$type(document.querySelector('.dialog input'), 'todo-2.txt');`);
  check('rename', await waitFor('$row("todo-2.txt") && !$row("todo.txt")'));
  await clickRow('todo-2.txt', '[title="More"]');
  await waitFor(`$t('.dialog .btn', 'Duplicate')`);
  await click('.dialog .btn', 'Duplicate');
  await waitFor('document.querySelector(".dialog input")');
  await click('.dialog .btn', 'Duplicate');          // accept the suggested "… copy" name
  check('duplicate (copy)', await waitFor('$row("todo-2 copy.txt") && $row("todo-2.txt")'));
  await click('[aria-label="New folder"]');
  await waitFor('document.querySelector(".dialog input")');
  await click('.dialog .btn', 'Create', `$type(document.querySelector('.dialog input'), 'sub');`);
  check('new folder', await waitFor('$row("sub")'));
  await js(`
    const input = document.querySelector('input[type=file]');
    const dt = new DataTransfer();
    dt.items.add(new File(['uploaded from the browser'], 'hello.txt', { type: 'text/plain' }));
    input.files = dt.files;
    input.dispatchEvent(new Event('change'));`);
  check('upload', await waitFor('$row("hello.txt")'));
  const up = await (await call('GET', '/api/files/content?path=%2Fsd%2Fui-test%2Fnotes%2Fhello.txt')).text();
  check('uploaded file has the right content', up === 'uploaded from the browser', up);
  // move a file into a subfolder with the "Move to…" picker
  await clickRow('todo-2 copy.txt', '[title="More"]');
  await waitFor(`$t('.dialog .btn', 'Move to…')`);
  await click('.dialog .btn', 'Move to…');
  await waitFor(`$t('.dialog .frow', 'sub')`);                 // picker lists the subfolders
  await click('.dialog .frow', 'sub');             // descend into sub
  await waitFor(`$t('.dialog .btn', 'Move here')`);
  await click('.dialog .btn', 'Move here');
  check('move to subfolder removes it from here', await waitFor('!$row("todo-2 copy.txt")'));
  await clickRow('sub');
  check('moved file is now in the subfolder', await waitFor('$row("todo-2 copy.txt")'));
  await click('[aria-label="Up one folder"]');
  await waitFor('$row("sub")');
  await clickRow('sub', '[title="Delete"]');
  await waitFor('document.querySelector(".dialog")');
  await click('.dialog .btn', 'Delete');
  check('delete', await waitFor('!$row("sub")'));
  await call('PUT', '/api/files/content?path=%2Fsd%2Fui-test%2Fnotes%2Ffrom-outside.txt', 'x', true);
  check('a change made elsewhere shows up by itself', await waitFor('$row("from-outside.txt")'));
  await shot('3-files');

  // ---- TOTP authenticator
  console.log('totp');
  await call('DELETE', '/api/files?path=%2Fsd%2Ftotp&recursive=1');
  await go('#app=totp');
  check('Authenticator opens', await waitFor('document.querySelector(".win .totp-form")'));
  await js(`$type(document.querySelector('.win [aria-label="Secret"]'), 'otpauth://totp/ACME:alice@example.com?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ&issuer=ACME&digits=8&period=30');`);
  check('otpauth paste fills the issuer', await waitFor(`document.querySelector('.win [aria-label="Issuer"]').value === 'ACME'`));
  check('otpauth paste extracts the raw secret', await waitFor(`document.querySelector('.win [aria-label="Secret"]').value === 'GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ'`));
  await click('.win .btn', 'Add');
  check('account appears with a live code', await waitFor(`[...document.querySelectorAll('.win .totp-card')].some((c) => c.querySelector('.totp-issuer')?.textContent === 'ACME' && /\\d/.test(c.querySelector('.totp-code')?.textContent || ''))`));
  await click('.win [aria-label="Remove ACME"]');
  await waitFor('document.querySelector(".dialog")');
  await click('.dialog .btn', 'Remove');
  check('removing the account clears it', await waitFor(`![...document.querySelectorAll('.win .totp-card')].some((c) => c.querySelector('.totp-issuer')?.textContent === 'ACME')`));
  await shot('4-totp');

  // ---- Notepad editor
  console.log('notepad');
  await call('PUT', '/api/files/content?path=%2Fsd%2Fnp-test.txt', 'first line', true);
  await go('#app=notepad');
  check('Notepad opens', await waitFor('document.querySelector(".win .np-editor")'));
  await click('.win .btn', 'Open');
  await waitFor(`$t('.dialog .frow', 'np-test.txt')`);
  await click('.dialog .frow', 'np-test.txt');
  check('Open loads the file text', await waitFor(`document.querySelector('.win .np-editor').value === 'first line'`));
  await js(`$type(document.querySelector('.win .np-editor'), 'first line\\nsecond line');`);
  await click('.win .btn', 'Save');
  let npSaved = '';
  for (let i = 0; i < 20 && npSaved !== 'first line\nsecond line'; i++) { await sleep(100); npSaved = await (await call('GET', '/api/files/content?path=%2Fsd%2Fnp-test.txt')).text(); }
  check('Save writes the edits back', npSaved === 'first line\nsecond line', npSaved);
  await shot('5-notepad');
  await call('DELETE', '/api/files?path=%2Fsd%2Fnp-test.txt');

  await go('#app=files');                 // reopen Files so the SD-removal checks below see it
  await waitFor('document.querySelector(".win .frow")');

  // ---- SD removal
  console.log('sd');
  await call('POST', '/api/_dev/sd', { present: false });
  check('Files says the card is gone', await waitFor('document.querySelector(".win .empty")?.textContent.includes("No SD card")'));
  check('status bar says No SD', await waitFor('document.querySelector(".bar").textContent.includes("No SD")'));
  await shot('4-no-sd');
  await call('POST', '/api/_dev/sd', { present: true });
  check('card back: Files lists again', await waitFor('document.querySelector(".win .frow")'));

  // ---- settings
  console.log('settings');
  await go('#app=settings');
  check('Settings opens', await waitFor('document.querySelector("input[type=range]")'));
  await js(`$type(document.querySelector('input[type=range]'), '25');`);
  await sleep(600);
  const st = await (await call('GET', '/api/settings')).json();
  check('brightness slider changes the watch', Math.abs(st.brightness - 25) <= 1, st);
  check('storage section shows the card', await waitFor('document.querySelector(".settings").textContent.includes("Safe to remove")'));
  await shot('5-settings');

  // ---- theme: changing the watch's colours recolours the desktop live
  console.log('theme');
  const accentNow = () => js(`return getComputedStyle(document.documentElement).getPropertyValue('--accent').trim().toLowerCase();`);
  await call('POST', '/api/_dev/theme', { preset: 1 });           // Ocean
  check('desktop follows the watch theme (Ocean)', await waitFor(`getComputedStyle(document.documentElement).getPropertyValue('--accent').trim().toLowerCase() === '#0088ff'`, 5000), await accentNow());
  // Every watch preset: the desktop takes its accent, and text on the accent stays readable (4.5:1).
  const contrastOk = await js(`
    const lin = (c) => { c /= 255; return c <= 0.03928 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4; };
    const L = (hex) => { const n = parseInt(hex.slice(1), 16); return 0.2126 * lin((n >> 16) & 255) + 0.7152 * lin((n >> 8) & 255) + 0.0722 * lin(n & 255); };
    const bad = [];
    for (let p = 0; p < 8; p++) {
      await fetch('/api/_dev/theme', { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ preset: p }) });
      const want = (await (await fetch('/api/device')).json()).theme.accent;
      const end = Date.now() + 4000;
      let acc = '';
      while (Date.now() < end) {
        acc = getComputedStyle(document.documentElement).getPropertyValue('--accent').trim().toLowerCase();
        if (acc === want) break;
        await new Promise((r) => setTimeout(r, 100));
      }
      const on = getComputedStyle(document.documentElement).getPropertyValue('--on-accent').trim();
      const [a, b] = [L(acc), L(on)].sort((x, y) => y - x);
      const ratio = (a + 0.05) / (b + 0.05);
      if (acc !== want || ratio < 4.5) bad.push({ p, want, acc, on, ratio: ratio.toFixed(1) });
    }
    return bad;`);
  check('desktop follows all 8 watch presets, text on the accent 4.5:1 or more', contrastOk.length === 0, contrastOk);
  await call('POST', '/api/_dev/theme', { preset: 7 });           // Mono, for the screenshot
  await waitFor(`getComputedStyle(document.documentElement).getPropertyValue('--accent').trim().toLowerCase() === '#ffffff'`, 4000);
  await shot('7b-theme-mono');
  await call('POST', '/api/_dev/theme', { preset: 0 });

  // ---- screen: the live picture, and taps / swipes on it reach the watch
  console.log('screen');
  await S('Emulation.clearDeviceMetricsOverride');
  await go('#app=screen');
  check('Screen shows frames', await waitFor('+document.querySelector(".screen-canvas")?.dataset.frames >= 1', 6000));
  check('the picture is not blank', await js(`
    const c = document.querySelector('.screen-canvas');
    const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
    let lit = 0; for (let i = 0; i < d.length; i += 4 * 97) if (d[i] + d[i + 1] + d[i + 2] > 60) lit++;
    return lit > 20;`));
  const fire = (type, fx, fy) => `(() => { const c = document.querySelector('.screen-canvas'); const r = c.getBoundingClientRect();
    c.dispatchEvent(new PointerEvent('${type}', { bubbles: true, pointerId: 7, clientX: r.left + r.width * ${fx}, clientY: r.top + r.height * ${fy} })); })();`;
  await js(fire('pointerdown', 0.5, 0.5) + fire('pointerup', 0.5, 0.5));
  await sleep(500);
  let last = await (await call('GET', '/api/_dev/input')).json();
  check('a click on the picture taps the watch there', last.type === 'tap' && Math.abs(last.x - 251) <= 3 && Math.abs(last.y - 205) <= 3, last);
  await js(fire('pointerdown', 0.5, 0.95) + fire('pointerup', 0.5, 0.3));
  await sleep(500);
  last = await (await call('GET', '/api/_dev/input')).json();
  check('a drag on the picture swipes', last.type === 'swipe' && last.y2 < last.y, last);
  // Swipe right to undo whatever the swipe opened, so the watch is left as found.
  await call('POST', '/api/input', { type: 'swipe', x: 40, y: 200, x2: 450, y2: 200 });
  await shot('8-screen');


  // ---- tools (P4): each app against the fake hardware
  const capsNow = (await (await fetch(`${BASE}/api/caps`)).json()).caps;
  const has = (c) => capsNow.includes(c);
  const listNames = async (dir) => ((await (await call('GET', `/api/files?path=${encodeURIComponent(dir)}`)).json().catch(() => ({}))).entries || []).map((e) => e.name);
  await call('POST', '/api/_dev/app', { name: '' });
  // The simulator really opens the app, which then has the radio. The mock only pretends.
  const isSimulator = (await call('GET', '/api/_dev/resources')).status === 200;
  const openOnWatch = (name) => call('POST', isSimulator ? '/api/_dev/launch' : '/api/_dev/app', { name });
  const closeOnWatch = async () => {
    if (!isSimulator) return call('POST', '/api/_dev/app', { name: '' });
    for (let attempt = 0; attempt < 5; attempt++) {
      await sleep(500);                                     // a swipe while the app slides in does not count
      await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
      await sleep(500);
      if ((await (await call('GET', '/api/_dev/resources')).json()).app === '') return;
    }
  };

  if (has('notify')) {
    console.log('notify');
    await go('#app=notify');
    check('Notify opens', await waitFor('document.querySelector(".win [name=title]")'));
    await click('.win .btn', 'Send to watch', `$type(document.querySelector('.win [name=title]'), 'Hello from the UI test');
      $type(document.querySelector('.win [name=body]'), 'Two lines\\nof text');
      document.querySelector('.win [data-level=warn]').click();`);
    check('a sent notification shows in the history', await waitFor('[...document.querySelectorAll(".win .note b")].some((b) => b.textContent === "Hello from the UI test")'));
    const ns = (await (await call('GET', '/api/notify')).json()).items || [];
    check('the watch has it, as a warning', ns[0]?.title === 'Hello from the UI test' && ns[0].level === 'warn', ns[0]);
    await shot('9-notify');
  }

  if (has('monitor')) {
    console.log('monitor');
    await go('#app=monitor');
    check('Monitor samples the watch', await waitFor('+document.querySelector(".monitor")?.dataset.samples >= 2', 6000));
    check('Monitor shows the battery and the open app', await js(`return /\\d+%/.test(document.querySelector('.monitor .stats').textContent) && document.querySelector('.monitor .stats').textContent.includes('Open on the watch');`));
    check('Monitor tails the watch log', await waitFor('document.querySelector(".logbox")?.textContent.includes("[")'));
    check('Monitor draws its graphs', await js(`
      const c = document.querySelector('.monitor canvas.chart'); const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
      let lit = 0; for (let i = 0; i < d.length; i += 4) if (d[i + 3] && d[i + 1] > 120) lit++; return lit > 20;`));
    await shot('10-monitor');
    if (has('memory')) await testMemoryPanel({ S, js, waitFor, check, shot, go });
  }

  if (has('sensors.imu')) {
    console.log('sensors');
    await go('#app=sensors');
    check('Sensors reads the IMU', await waitFor('+document.querySelector(".sensors")?.dataset.reads >= 1', 4000));
    const s1 = await js(`return document.querySelector('.sensors').dataset.seq;`);
    check('Sensors updates live', await waitFor(`document.querySelector('.sensors').dataset.seq !== ${JSON.stringify(s1)}`, 4000));
    check('heading shown in degrees', await js(`return /\\d+\\.\\d°/.test(document.querySelector('.sensors .stats').textContent);`));
    await shot('11-sensors');
  }

  if (has('gnss')) {
    console.log('gnss');
    const hadTracks = (await call('GET', '/api/files?path=%2Fsd%2Ftracks')).ok;
    await call('PUT', '/api/files/content?path=%2Fsd%2Ftracks%2Fui-test.gpx', `<?xml version="1.0"?><gpx version="1.1" creator="test"><trk><trkseg>
      <trkpt lat="52.2290" lon="21.0110"/><trkpt lat="52.2295" lon="21.0120"/><trkpt lat="52.2301" lon="21.0131"/></trkseg></trk></gpx>`, true);
    made.push(hadTracks ? '/sd/tracks/ui-test.gpx' : '/sd/tracks');
    await go('#app=gnss');
    check('GNSS shows a fix', await waitFor('document.querySelector(".gnss")?.dataset.fix === "1" && /52\\.2\\d+/.test(document.querySelector(".gnss .stats").textContent)', 5000));
    check('sky plot has satellites', await waitFor('+document.querySelector(".gnss canvas.dial")?.dataset.sats > 0'));
    check('map draws the position', await waitFor('+document.querySelector(".gnss canvas.map")?.dataset.points >= 1'));
    await waitFor('[...document.querySelectorAll(".gnss select option")].some((o) => o.value.endsWith("ui-test.gpx"))');
    await js(`const sel = document.querySelector('.gnss select'); sel.value = '/sd/tracks/ui-test.gpx'; sel.dispatchEvent(new Event('change'));`);
    check('a GPX track from the card is drawn', await waitFor('+document.querySelector(".gnss canvas.map")?.dataset.gpxPoints === 3'));
    await shot('12-gnss');
  }

  if (has('wardrive')) {
    console.log('wardrive');
    // Normalize firmware-side session state first: it persists across runs on a long-lived watch.
    await call('POST', '/api/wardrive/stop', {});
    await call('POST', '/api/wardrive/clear', {});
    await go('#app=wardrive');
    check('Wardrive opens', await waitFor('document.querySelector(".win .wardrive .toolbar")'));
    await click('.win .wardrive .btn', 'Start');
    check('starting enables Scan now', await waitFor(`[...document.querySelectorAll('.win .wardrive .btn')].some((b) => /Scan now/.test(b.textContent) && !b.disabled)`));
    await click('.win .wardrive .btn', 'Scan now');
    check('a scan logs an access point with a position', await waitFor('document.querySelector(".win .wd-list tbody tr .wd-fix")', 8000));
    check('the status shows how many have a fix', await waitFor(`/with a fix/.test(document.querySelector('.win .wardrive .wd-status')?.textContent || '')`));
    await waitFor(`[...document.querySelectorAll('.win .wardrive .btn')].some((b) => /Export CSV/.test(b.textContent) && !b.disabled)`);
    await click('.win .wardrive .btn', 'Export CSV');
    let wrote = false;
    for (let i = 0; i < 40 && !wrote; i++) {
      await new Promise((x) => setTimeout(x, 150));
      const ls = await call('GET', '/api/files?path=%2Fsd%2Fwardrive');
      if (!ls.ok) continue;
      const j = await ls.json();
      wrote = (j.entries || []).some((e) => /\.csv$/.test(e.name));
    }
    check('Export writes a WiGLE CSV to /sd/wardrive', wrote);
    made.push('/sd/wardrive');
    await shot('13-wardrive');
    // Leave the watch's session stopped and empty so a rerun starts clean.
    await call('POST', '/api/wardrive/stop', {});
    await call('POST', '/api/wardrive/clear', {});
  }

  if (has('lora')) {
    console.log('lora');
    await call('PATCH', '/api/lora/config', { listen: false });
    await go('#app=lora');
    check('LoRa opens', await waitFor('document.querySelector(".lora .composer input")'));
    await click('.lora .btn', 'Not listening');
    check('Listening turns receive on', await waitFor('$t(".lora .btn", "Listening")'));
    await click('.lora .btn', 'Send', `$type(document.querySelector('.lora .composer input'), 'ping from the UI test');`);
    check('the sent message shows', await waitFor('[...document.querySelectorAll(".bubble.tx")].some((b) => b.textContent.includes("ping from the UI test"))'));
    check('the reply arrives', await waitFor('[...document.querySelectorAll(".bubble.rx")].some((b) => b.textContent.includes("ack: ping from the UI test"))', 5000));
    await click('.lora [data-tab=radio]');
    await waitFor('document.querySelector(".lora [name=sf]")');
    await click('.lora .btn', 'Apply', `const sf = document.querySelector('.lora [name=sf]'); sf.value = '9';`);
    const lc = await askUntil(async () => (await call('GET', '/api/lora/config')).json(), (c) => c.sf === 9);
    check('radio settings apply to the watch', lc.sf === 9 && lc.listen === true, lc);
    const loraBefore = await listNames('/sd/data/lora');
    await click('.lora .btn', 'Save log');
    const saved = await askUntil(async () => (await listNames('/sd/data/lora')).filter((n) => !loraBefore.includes(n)), (names) => names.length);
    check('Save log writes the log to the card', saved.length === 1 && /^log-.*\.json$/.test(saved[0]), saved);
    saved.forEach((n) => made.push(`/sd/data/lora/${n}`));
    await shot('13-lora');
    await openOnWatch('LoRa Hub');
    await go('#app=lora');
    check('LoRa Hub open on the watch: the desktop says so', await waitFor('document.querySelector(".win .notice")?.textContent.includes("Close LoRa Hub on the watch")'));
    await closeOnWatch();
    await click('.win .notice .btn', 'Try again');
    check('and works again once it is closed', await waitFor('document.querySelector(".lora .composer input")'));
    await call('PATCH', '/api/lora/config', { sf: 12, listen: false });
  }

  if (has('nfc')) {
    console.log('nfc');
    await go('#app=nfc');
    check('NFC opens', await waitFor('$t(".win .btn", "Scan")'));
    await click('.win .btn', 'Scan');
    check('scanning counts down', await waitFor('/Hold a tag to the watch… \\d+ s/.test(document.querySelector(".win .toolbar").textContent)'));
    check('a tag held to the watch shows', await waitFor('document.querySelector(".uid")?.textContent.length > 4', 5000));
    const uid = await js(`return document.querySelector('.uid').textContent;`);
    check('its NDEF records are listed', await js(`return document.querySelectorAll('.nfc-tag tbody tr').length >= 1;`));
    await click('.nfc-tag .btn', 'Save');
    const base = `/sd/nfc/nfc_${uid.replace(/[^0-9a-f]/gi, '').toUpperCase()}`;
    const nfcGet = async (p) => { const r = await call('GET', `/api/files/content?path=${encodeURIComponent(p)}`); return r.ok ? r.text() : null; };
    const nfcReplay = await askUntil(() => nfcGet(`${base}.replay`), (text) => text);       // written after the .txt
    const nfcSaved = await nfcGet(`${base}.txt`);
    check('Save keeps the tag in the watch\'s /nfc catalog', !!nfcSaved?.startsWith('NFC capture') && nfcSaved.includes(`uid: ${uid}`), nfcSaved);
    check('with a replay line NFC Card can re-emit', /^(URL|TEXT)\|.+/.test(nfcReplay || ''), nfcReplay);
    made.push(`${base}.txt`, `${base}.replay`, '/sd/nfc/_last.replay');
    await click('.win .btn', 'Stop');
    check('Stop turns the reader off', await waitFor('$t(".win .btn", "Scan")'));
    await shot('14-nfc');
  }

  if (has('recorder')) {
    console.log('recorder');
    const recBefore = await listNames('/sd/data/recordings');
    await go('#app=recorder');
    check('Recorder opens', await waitFor('document.querySelector(".rec-btn")'));
    await click('.rec-btn');
    check('recording runs, with a level', await waitFor('document.querySelector(".rec-btn.on") && parseFloat(document.querySelector(".rec-head .bar-meter i").style.width) > 0', 4000));
    await sleep(1200);
    await click('.rec-btn');
    check('stop: the recording is listed', await waitFor(`[...document.querySelectorAll('.rec-row')].some((r) => !${JSON.stringify(recBefore)}.includes(r.dataset.name))`, 4000));
    const newRec = (await listNames('/sd/data/recordings')).filter((n) => !recBefore.includes(n));
    newRec.forEach((n) => made.push(`/sd/data/recordings/${n}`));
    const ent = ((await (await call('GET', '/api/files?path=%2Fsd%2Fdata%2Frecordings')).json()).entries || []).find((e) => e.name === newRec[0]);
    check('it is a WAV with sound in it', newRec.length === 1 && ent?.size > 16000, ent);
    if (has('audio.play')) {
      await click(`.rec-row[data-name="${newRec[0]}"] .btn`);
      check('Play on watch plays it on the speaker', await waitFor('document.querySelector(".audio-state")?.textContent.startsWith("Playing")', 3000));
      const au = await (await call('GET', '/api/audio')).json();
      check('the watch reports it playing', au.playing && au.path.endsWith(newRec[0]), au);
      await call('POST', '/api/audio/stop', {});
    }
    await shot('15-recorder');
  }

  if (has('wifi.scan') || has('ble.scan')) {
    console.log('scanners');
    await go('#app=scanners');
    if (has('wifi.scan')) check('Wi-Fi networks are listed', await waitFor('document.querySelectorAll(".wifi-list .scan-row").length >= 3', 6000));
    if (has('ble.scan')) {
      if (has('wifi.scan')) await click('.scanners [data-tab=ble]');       // no tabs with Bluetooth alone
      check('Bluetooth devices are listed', await waitFor('document.querySelectorAll(".ble-list .scan-row").length >= 3', 6000));
      const rssi = await js(`return [...document.querySelectorAll('.ble-list .scan-row .sig')].map((s) => parseInt(s.textContent.match(/-\\d+/)[0]));`);
      check('strongest first', rssi.every((v, i) => !i || v <= rssi[i - 1]), rssi);
    }
    await shot('16-scanners');
  }

  // ---- P5 tools ----
  if (has('link.espnow')) {
    console.log('link');
    await call('POST', '/api/link/enable', { on: false });            // start from off
    await go('#app=link');
    check('Link opens', await waitFor('document.querySelector(".link")'));
    await waitFor('$t(".link .btn", "Link off")');
    await click('.link .btn', 'Link off');
    check('Link turns on', await waitFor('$t(".link .btn", "Link on")', 4000));
    await call('POST', '/api/_dev/link', {});                          // a watch appears in range
    check('a peer shows up', await waitFor('document.querySelectorAll(".link .tbl tbody tr").length >= 1', 4000));
    await call('PUT', '/api/files/content?path=%2Fsd%2Fui-test%2Fsend.txt', 'x'.repeat(60000), true);
    await click('.link .btn', 'Send', `$type(document.querySelector('.link .form input'), '/sd/ui-test/send.txt');
              const sel = document.querySelector('.link select'); sel.selectedIndex = sel.options.length - 1;
              sel.dispatchEvent(new Event('change', { bubbles: true }));`);
    check('a transfer shows progress', await waitFor('document.querySelector(".link .progress i")', 4000));
    check('the transfer finishes', await waitFor('/Done/.test(document.querySelector(".link")?.textContent || "")', 6000));
    await shot('18-link');
  }

  if (has('usb.hid')) {
    console.log('hid');
    await call('POST', '/api/_dev/hid', { available: false });
    await go('#app=hid');
    check('BadUSB opens', await waitFor('document.querySelector(".hid")'));
    check('shows the authorisation warning', await waitFor('[...document.querySelectorAll(".hid .callout")].some((c) => /authorised/i.test(c.textContent))'));
    check('greys out while no host', await waitFor('document.querySelector(".hid .btn[disabled]")'));
    await call('POST', '/api/_dev/hid', { available: true });
    check('ready once a host enumerates it', await waitFor('[...document.querySelectorAll(".hid .callout")].some((c) => /ready/i.test(c.textContent))', 4000));
    await click('.hid .btn', 'Type', `$type(document.querySelector('.hid input.field'), 'hello');`);
    check('typing a line is accepted', await waitFor('!window.__err', 1500) !== false, errors[errors.length - 1]);
    await click('.hid .btn', 'Run', `document.querySelector('.hid textarea').value = 'STRING a\\nENTER\\nSTRING b\\n';`);
    check('a script runs line by line', await waitFor('/line \\d+\\/\\d+/.test(document.querySelector(".hid .toolbar")?.textContent || "") || /Arming/.test(document.body.textContent)', 4000));
    await shot('19-hid');
    await call('POST', '/api/_dev/hid', { available: false });
  }

  if (has('wifi.tools')) {
    console.log('wifitools');
    await go('#app=wifitools');
    check('Net Tools opens', await waitFor('document.querySelector(".wifitools")'));
    check('shows the connection', await waitFor('document.querySelector(".wifitools .srow .mono")'));
    await click('.wifitools .btn', 'Resolve', `$type(document.querySelector('.wifitools input.field'), 'example.com');`);
    check('a DNS lookup answers', await waitFor('/→/.test(document.querySelector(".wifitools")?.textContent || "")', 4000));
    await click('.wifitools .btn', 'Connect');
    check('a TCP test answers', await waitFor('/TCP .*(open|refused)/.test(document.body.textContent)', 4000));
    check('the channel chart draws', await waitFor('document.querySelectorAll(".wifitools .chanbar").length === 13', 4000));
    check('a best channel is marked', await waitFor('document.querySelector(".wifitools .chanbar.best")'));
    await shot('20-wifitools');
  }

  if (has('ota')) {
    console.log('ota');
    await go('#app=ota');
    check('Update opens', await waitFor('document.querySelector(".ota")'));
    check('shows the running slot', await waitFor('[...document.querySelectorAll(".ota .srow .mono")].some((x) => /app[01]/.test(x.textContent))'));
    check('commit is disabled before an upload', await waitFor('$t(".ota .btn", "Reboot into new firmware")?.disabled === true'));
    // Upload a fake image straight through the API (a DataTransfer file is awkward in CDP).
    const img = Buffer.concat([Buffer.from([0xe9]), Buffer.alloc(2048)]);
    const up = await fetch(`${BASE}/api/ota/upload`, { method: 'POST', headers: { cookie }, body: img });
    check('upload accepts a valid image', up.status === 200, up.status);
    check('state becomes ready (via event)', await waitFor('$t(".ota .btn", "Reboot into new firmware")?.disabled === false', 4000));
    await shot('21-ota');
    await call('POST', '/api/ota/commit', {});                         // reset mock to idle; no reboot
  }

  // ---- P9 security apps ----
  await call('POST', '/api/_dev/app', { name: 'Files' });  // no security app holds the radio
  if (has('wifi.sniffer')) {
    console.log('P9 sniffer');
    await call('POST', '/api/sniffer/stop', {});
    await go('#app=sniffer');
    check('Sniffer opens from launchpad registry', await waitFor('document.querySelector(".sniffer")'));
    await click('.sniffer .btn', 'Start capture');
    check('Sniffer starts and reports real state', await waitFor('/CAPTURING/.test(document.querySelector(".sniffer")?.textContent || "")'));
    await call('POST', '/api/_dev/sniffer', { kind: 'beacon', count: 2 });
    await call('POST', '/api/_dev/sniffer', { kind: 'eapol', msg: 1, count: 1 });
    check('Sniffer shows live analysis and AP details', await waitFor('/Beacons/.test(document.querySelector(".sniffer")?.textContent || "") && /TestNet/.test(document.querySelector(".sniffer")?.textContent || "") && /EAPOL/.test(document.querySelector(".sniffer")?.textContent || "")'));
    await click('.sniffer .btn', 'Stop and save');
    check('Sniffer stops and saves', await waitFor('/STOPPED/.test(document.querySelector(".sniffer")?.textContent || "")'));
    await shot('22-sniffer');
  }
  if (has('airspace')) {
    console.log('P9 airspace');
    await call('POST', '/api/airspace/stop', {});
    await go('#app=airspace');
    await click('.airspace .btn', 'Start monitor');
    check('Airspace monitors', await waitFor('/MONITORING/.test(document.querySelector(".airspace")?.textContent || "")'));
    await call('POST', '/api/_dev/airspace', { type: 'deauth_flood', detail: 'Lab flood' });
    check('Airspace displays textual alert and counters', await waitFor('/deauth flood/i.test(document.querySelector(".airspace")?.textContent || "") && /Lab flood/.test(document.querySelector(".airspace")?.textContent || "")'));
    await call('POST', '/api/airspace/stop', {});
  }
  if (has('sentinel')) {
    console.log('P9 sentinel');
    await call('POST', '/api/sentinel/stop', {});
    await go('#app=sentinel');
    await click('.sentinel .btn', 'Start passive scan');
    await waitFor(`$t('.sentinel .btn', 'Stop')?.disabled === false`);        // a tracker before the scan is refused
    await call('POST', '/api/_dev/sentinel', { addr: '02:00:00:00:00:0a', kind: 'Find My', age_s: 300, sightings: 4 });
    check('Sentinel shows classified persistent tracker', await waitFor('/Find My/.test(document.querySelector(".sentinel")?.textContent || "") && /Persistent/.test(document.querySelector(".sentinel")?.textContent || "")'));
    check('Sentinel explains heuristic, not proof', await js('return /does not prove stalking/.test(document.querySelector(".sentinel").textContent);'));
    await call('POST', '/api/sentinel/stop', {});
  }
  if (has('presence.peers') || has('presence.csi')) {
    console.log('P9 CSI presence and nearby peers');
    await call('POST', '/api/presence/stop', {});
    await call('POST', '/api/presence/csi/stop', {});
    await go('#app=presence');
    check('Presence opens with CSI limitations explained', await waitFor('document.querySelector(".presence") && /not a camera, person counter/.test(document.querySelector(".presence").textContent)'));
    if (has('presence.csi')) {
      await click('.presence .btn', 'Start sensing');
      // Frames that arrive before sensing has started are not counted.
      check('CSI sensing starts with calibration', await waitFor('/CALIBRATING/.test(document.querySelector(".presence")?.textContent || "")'));
      await call('POST', '/api/_dev/presence-csi', { pattern: 'stable', count: 64 });
      check('CSI stable calibration renders clear', await waitFor('/CLEAR/.test(document.querySelector(".presence")?.textContent || "")'));
      await call('POST', '/api/_dev/presence-csi', { pattern: 'motion', count: 64 });
      check('CSI motion renders live score and presence', await waitFor('/MOTION/.test(document.querySelector(".presence")?.textContent || "") && /Motion score/.test(document.querySelector(".presence")?.textContent || "")'));
      await call('POST', '/api/_dev/presence-csi', { pattern: 'stable', count: 64 });
      check('CSI UI shows latched presence after motion', await waitFor('/PRESENT/.test(document.querySelector(".presence")?.textContent || "")'));
      check('CSI history graph renders bounded session buckets', await waitFor('document.querySelector(".presence .history-panel canvas")?.width > 0 && /buckets/.test(document.querySelector(".presence .history-panel")?.textContent || "")'));
      await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'stable', count: 64 });
      await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'motion', count: 64 });
      check('Faro zone moves independently in desktop', await waitFor('/MOTION/.test(document.querySelector(".presence .faro-zone")?.textContent || "") && /02:00:00:00:00:f1/.test(document.querySelector(".presence .faro-zone")?.textContent || "")'));
      check('Router zone remains latched during Faro motion', await js('return /PRESENT/.test(document.querySelector(".presence .grid2 .panel")?.textContent || "");'));
      await click('.presence .btn', 'Arm alarm', `$type(document.querySelector('.presence select[aria-label="Alarm exit delay"]'), '5');
                $type(document.querySelector('.presence select[aria-label="Alarm siren duration"]'), '10');`);
      check('Alarm arms through desktop controls', await waitFor('/ARMING/.test(document.querySelector(".presence .alarm-panel")?.textContent || "")'));
      await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 5000 });
      await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 1600 });
      await call('POST', '/api/_dev/presence-csi', { zone: 'faro', pattern: 'motion', count: 64 });
      const alarmDebug = await (await call('GET', '/api/presence')).json();
      check('Desktop shows triggered Faro alarm', await waitFor('/TRIGGERED/.test(document.querySelector(".presence .alarm-panel")?.textContent || "") && /faro/.test(document.querySelector(".presence .alarm-panel")?.textContent || "")'), { alarm: alarmDebug.alarm, rendered: await js('return document.querySelector(".presence .alarm-panel")?.textContent;') });
      await call('POST', '/api/_dev/presence-csi', { count: 0, advance_ms: 10000 });
      check('Desktop alarm times out', await waitFor('/OFF/.test(document.querySelector(".presence .alarm-panel")?.textContent || "")'));
      await click('.presence .btn', 'Arm alarm');
      await waitFor('/ARMING/.test(document.querySelector(".presence .alarm-panel")?.textContent || "")');
      await click('.presence .btn', 'Disarm alarm');
      check('Desktop alarm disarms manually', await waitFor('/OFF/.test(document.querySelector(".presence .alarm-panel")?.textContent || "")'));
      await click('.presence .faro-transmitter summary');
      await click('.presence .btn', 'Stop sensing');
      await waitFor(`!$t('.presence .btn', 'Start discovery')?.disabled && !$t('.presence .btn', 'Start sensing')?.disabled`);
      await click('.presence .btn', 'Start Faro transmitter');
      check('Desktop Faro transmitter starts', await waitFor('/TRANSMITTING/.test(document.querySelector(".presence .faro-transmitter")?.textContent || "") && /accepted/.test(document.querySelector(".presence .faro-transmitter")?.textContent || "")'));
      await click('.presence .btn', 'Stop Faro transmitter');
      check('Desktop Faro transmitter stops', await waitFor('/STOPPED/.test(document.querySelector(".presence .faro-transmitter")?.textContent || "")'));
    }
    await click('.presence .btn', 'Start discovery');
    await waitFor(`$t('.presence .btn', 'Stop discovery')?.disabled === false`);
    await call('POST', '/api/_dev/presence', { mac: '02:00:00:00:00:0b', name: 'Lab Watch' });
    check('Nearby peer appears in separate list', await waitFor('/Lab Watch/.test(document.querySelector(".presence")?.textContent || "")'));
    await call('POST', '/api/presence/stop', {});
  }
  if (has('fido2')) {
    console.log('P9 FIDO2');
    await call('POST', '/api/_dev/fido2', { available: false, reset: true });
    await go('#app=fido2');
    check('FIDO2 disables actions while unavailable', await waitFor('document.querySelector(".fido2 .btn.primary")?.disabled === true'));
    await call('POST', '/api/_dev/fido2', { available: true });
    check('FIDO2 enables only when transport exists', await waitFor('document.querySelector(".fido2 .btn.primary")?.disabled === false'));
    await click('.fido2 .btn', 'Register', `$type(document.querySelector('.fido2 input[aria-label="Relying party hostname"]'), 'example.com');
              $type(document.querySelector('.fido2 input[aria-label="User name"]'), 'alice');`);
    check('FIDO2 registered credential appears', await waitFor('[...document.querySelectorAll(".fido2 .list .note b")].some(x => x.textContent === "example.com")'));
    await waitFor('[...document.querySelectorAll(".fido2 .btn")].some(x => x.textContent.trim() === "Remove" && !x.disabled)');
    await click('.fido2 .btn', 'Remove');
    check('credential deletion asks confirmation', await waitFor('document.querySelector(".scrim") && /Remove credential/.test(document.querySelector(".scrim").textContent)'));
    await click('.scrim .btn.danger');
    check('credential removed after confirmation', await waitFor('/No credentials registered/.test(document.querySelector(".fido2")?.textContent || "")'));
    await call('POST', '/api/_dev/fido2', { available: false });
  }
  if (has('evil.portal')) {
    console.log('P9 evil portal');
    await call('POST', '/api/evilportal/stop', {});
    await call('PUT', '/api/files/content?path=%2Fsd%2Fdata%2Fevilportal%2Fportals%2Fuitest.html', '<html><body><form method="post" action="/login"><input name="username"><input type="password" name="password"></form></body></html>', true);
    await call('POST', '/api/evilportal/templates/reload', {});
    await go('#app=evilportal');
    check('custom SD template appears in portal picker', await waitFor('[...document.querySelectorAll(".evilportal select[aria-label=\'Portal template\'] option")].some(o => /uitest · SD/.test(o.textContent))'));
    await click('.evilportal .btn', 'Start portal');
    check('portal start requires consent dialog', await waitFor('document.querySelector(".scrim") && /credential-capture portal/.test(document.querySelector(".scrim").textContent)'));
    await click('.scrim .btn', 'I am authorized — start');
    check('portal reports active state', await waitFor('/ACTIVE/.test(document.querySelector(".evilportal")?.textContent || "")'));
    await click('.evilportal .btn', 'Stop');
    check('portal stops', await waitFor('/Portal stopped/.test(document.querySelector(".evilportal")?.textContent || "")'));
    if (has('evil.portal.clone')) {
      await click('.evilportal .btn', 'Clone current SSID', `$type(document.querySelector('.evilportal input[aria-label="Portal SSID"]'), 'UI Open Lab');`);
      check('page cloning asks authorization', await waitFor('document.querySelector(".scrim") && /Clone an authorized lab portal/.test(document.querySelector(".scrim").textContent)'));
      await click('.scrim .btn', 'I am authorized — clone');
      check('desktop shows asynchronous cloning state', await waitFor('/Joining the open lab AP/.test(document.querySelector(".evilportal")?.textContent || "")'));
      await call('POST', '/api/_dev/evilportal', { action: 'clone', ok: true });
      check('cloned SD page appears in template catalog', await waitFor('/Saved cloned.html/.test(document.querySelector(".evilportal")?.textContent || "") && [...document.querySelectorAll(".evilportal select[aria-label=\'Portal template\'] option")].some(o => /cloned · SD/.test(o.textContent))'));
    }
    if (has('evil.portal.coherentTwin') && has('evil.portal.verify')) {
      await call('PUT', '/api/evilportal/settings', { verify: true, pwdMode: 2 });
      await click('.evilportal .btn', 'Start portal', `$t('.evilportal .tab', 'Evil Twin').click();
        $type(document.querySelector('.evilportal input[aria-label="Target AP BSSID"]'), '02:00:00:00:00:60');
        document.querySelector('.evilportal input[aria-label="Start WPA2-coherent twin"]').click();
        $type(document.querySelector('.evilportal input[aria-label="Authorized lab AP PSK"]'), 'lab-password');`);
      await waitFor('document.querySelector(".scrim")');
      await click('.scrim .btn', 'I am authorized — start');
      check('desktop starts WPA2-coherent twin', await waitFor('/WPA2-coherent twin · UI Open Lab/.test(document.querySelector(".evilportal")?.textContent || "")'));
      await call('POST', '/api/_dev/evilportal', { action: 'creds', username: 'lab-user', password: 'lab-password' });
      check('desktop shows pending PSK verification', await waitFor('/PSK checking/.test(document.querySelector(".evilportal")?.textContent || "")'));
      await call('POST', '/api/_dev/evilportal', { action: 'verify', valid: true });
      check('desktop shows valid PSK result without exposing password', await waitFor('[...document.querySelectorAll(".evilportal .list")].some(x => x.textContent.includes("lab-user") && /PSK valid/.test(x.textContent) && !x.textContent.includes("lab-password"))'));
      await click('.evilportal .btn', 'Stop');
      await waitFor('/Portal stopped/.test(document.querySelector(".evilportal")?.textContent || "")');
    }
    if (has('evil.portal.karma')) {
      await click('.evilportal .tab', 'KARMA');
      await click('.evilportal .btn', 'Scan probes');
      check('probe scan asks authorization', await waitFor('document.querySelector(".scrim") && /Scan nearby probe requests/.test(document.querySelector(".scrim").textContent)'));
      await click('.scrim .btn', 'I am authorized — scan');
      await waitFor('/Discovering nearby probe requests/.test(document.querySelector(".evilportal")?.textContent || "")');
      await call('POST', '/api/_dev/evilportal', { action: 'probe', ssid: 'UI Hidden', mac: '02:00:00:00:00:31', hits: 2 });
      check('discovered probe and client metadata render', await waitFor('[...document.querySelectorAll(".evilportal .list button.note")].some(x => /UI Hidden/.test(x.textContent) && /2 hits · 1 clients/.test(x.textContent))'));
      await click('.evilportal .btn', 'Stop');
      await waitFor('/Portal stopped/.test(document.querySelector(".evilportal")?.textContent || "")');
      await click('.evilportal .btn', 'Start portal', `[...document.querySelectorAll('.evilportal .list button.note')].find(x => /UI Hidden/.test(x.textContent)).click();`);
      await waitFor('document.querySelector(".scrim")');
      await click('.scrim .btn', 'I am authorized — start');
      check('KARMA UI starts selected discovered SSID', await waitFor('/KARMA core · UI Hidden/.test(document.querySelector(".evilportal")?.textContent || "")'));
      await click('.evilportal .btn', 'Stop');
      // While the portal is open, it answers for the desktop too: the next page would be its login.
      await waitFor('/Portal stopped/.test(document.querySelector(".evilportal")?.textContent || "")');
    }
    await call('DELETE', '/api/files?path=%2Fsd%2Fdata%2Fevilportal%2Fportals%2Fuitest.html&recursive=1');
    await call('DELETE', '/api/files?path=%2Fsd%2Fdata%2Fevilportal%2Fportals%2Fcloned.html&recursive=1');
    await call('POST', '/api/evilportal/templates/reload', {});
  }
  if (has('deauth.flood')) {
    console.log('P9 deauth flood');
    await call('POST', '/api/deauthflood/stop', {});
    await go('#app=deauthflood');
    await click('.deauthflood .btn', 'Scan APs');
    check('deauth scan lists targets', await waitFor('document.querySelectorAll(".deauthflood .list button.note").length > 0', 20000));
    await click('.deauthflood .list button.note');
    await click('.deauthflood .btn', 'Start test');
    check('deauth start asks consent', await waitFor('document.querySelector(".scrim") && /deauthentication test/.test(document.querySelector(".scrim").textContent)'));
    await click('.scrim .btn', 'Start test');
    check('deauth reports injecting', await waitFor('/INJECTING/.test(document.querySelector(".deauthflood")?.textContent || "")'));
    await call('POST', '/api/deauthflood/stop', {});
    if (has('deauth.campaign')) {
      await waitFor('/STOPPED/.test(document.querySelector(".deauthflood")?.textContent || "") && !$t(\'.deauthflood .btn\', \'Start selected campaign\').disabled');
      await click('.deauthflood .btn', 'Start selected campaign', `document.querySelectorAll('.deauthflood .list button.note')[2].click();
        $type(document.querySelector('.deauthflood input[aria-label="Frames per campaign target"]'), '2');`);
      check('deauth campaign asks authorization for all selected targets', await waitFor('document.querySelector(".scrim") && /multi-target deauthentication campaign/.test(document.querySelector(".scrim").textContent)'));
      await click('.scrim .btn', 'Start campaign');
      check('deauth campaign renders independent target progress', await waitFor('/2\\/2 complete/.test(document.querySelector(".deauthflood")?.textContent || "") && [...document.querySelectorAll(".deauthflood .list .note")].some(x => /2\\/2 accepted/.test(x.textContent))'));
      check('deauth campaign completion renders reconnect health', await waitFor('/connected · \\d+ ms · 1 attempt/.test(document.querySelector(".deauthflood")?.textContent || "")'));
    }
  }
  if (has('beacon.spam')) {
    console.log('P9 beacon spam');
    await call('POST', '/api/beaconspam/stop', {});
    await go('#app=beaconspam');
    await click('.beaconspam .btn', 'Start test');
    check('beacon start asks consent', await waitFor('document.querySelector(".scrim") && /beacon injection/.test(document.querySelector(".scrim").textContent)'));
    await click('.scrim .btn', 'Start test');
    check('beacon reports injecting', await waitFor('/INJECTING/.test(document.querySelector(".beaconspam")?.textContent || "")'));
    await call('POST', '/api/beaconspam/stop', {});
    if (has('beacon.campaign')) {
      await waitFor('/STOPPED/.test(document.querySelector(".beaconspam")?.textContent || "")');
      await click('.beaconspam .btn', 'Run finite campaign', `$type(document.querySelector('.beaconspam input[aria-label="Generated SSID count"]'), '3');
        $type(document.querySelector('.beaconspam input[aria-label="Beacon frames per SSID"]'), '2');`);
      check('beacon campaign asks controlled-environment consent', await waitFor('document.querySelector(".scrim") && /finite beacon campaign/.test(document.querySelector(".scrim").textContent)'));
      await click('.scrim .btn', 'Start campaign');
      check('beacon campaign renders per-SSID completion', await waitFor('/3\\/3 complete/.test(document.querySelector(".beaconspam")?.textContent || "") && [...document.querySelectorAll(".beaconspam .list .note")].filter(x => /2\\/2 accepted/.test(x.textContent)).length === 3'));
      check('beacon campaign renders reconnect health', await waitFor('/connected · \\d+ ms · 1 attempt/.test(document.querySelector(".beaconspam")?.textContent || "")'));
    }
  }

  // ---- Wi-Fi pause (simulator only: the mock has no watch apps). A Bluetooth app opening on the
  // watch pauses Wi-Fi; the desktop hears why (system.wifi.pausing) before its link goes down.
  if ((await call('GET', '/api/_dev/resources')).ok) {
    console.log('Wi-Fi pause');
    await go('');
    await waitFor('document.querySelector(".tray-btn")');
    await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
    let told = false;
    for (const end = Date.now() + 4000; !told && Date.now() < end; await sleep(200)) {
      told = await js(`document.querySelector('.tray-btn').click();
        const ok = [...document.querySelectorAll('.tray-panel .note')].some((n) =>
          n.querySelector('b')?.textContent === 'Wi-Fi paused' && /BLE Scanner on the watch needs Bluetooth/.test(n.textContent));
        if (document.querySelector('.tray-panel')) document.querySelector('.tray-btn').click();
        return ok;`);
    }
    check('a Bluetooth app on the watch: the tray says Wi-Fi paused, and for which app', told);
    for (let i = 0; i < 3; i++) {          // back on the watch, once its open slide is over
      await sleep(400);
      await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
      if ((await (await call('GET', '/api/_dev/resources')).json())?.app === '') break;
    }
  }

  // ---- phone
  console.log('phone layout');
  await S('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 2, mobile: true });
  await go('#app=files');
  await waitFor('document.querySelector(".win .frow")');
  check('app is full screen on a phone', await js(`const r = document.querySelector('.win').getBoundingClientRect(); return r.width >= 389 && r.left === 0;`));
  check('no sideways scroll', await js('return document.documentElement.scrollWidth <= 390;'));
  await shot('6-phone-files');
  await click('.win .back');
  check('back returns to the launcher', await waitFor('!document.querySelector(".win") && document.querySelector(".tile")'));
  await shot('7-phone-launcher');
  if (has('lora')) {
    await go('#app=lora');
    await waitFor('document.querySelector(".lora .composer input")');
    check('a tool app fits the phone (LoRa)', await js('return document.documentElement.scrollWidth <= 390 && document.querySelector(".lora .composer").getBoundingClientRect().right <= 390;'));
    await shot('17-phone-lora');
  }

  check('no JavaScript errors', errors.length === 0, errors);
} catch (e) {
  failed++;
  console.log(`  FAIL  ${e.message}`);
} finally {
  await call('DELETE', '/api/files?path=%2Fsd%2Fui-test&recursive=1').catch(() => {});
  for (const p of made) await call('DELETE', `/api/files?path=${encodeURIComponent(p)}&recursive=1`).catch(() => {});
  await call('POST', '/api/_dev/app', { name: '' }).catch(() => {});
  await call('POST', '/api/_dev/hid', { available: false }).catch(() => {});
  await call('POST', '/api/link/enable', { on: false }).catch(() => {});
  // Leave the card as it was: remove only what the test put there.
  if (!hadDesktop) await call('DELETE', '/api/files?path=%2Fsd%2Fweb&recursive=1').catch(() => {});
  if (!hadData) await call('DELETE', '/api/files?path=%2Fsd%2Fdata&recursive=1').catch(() => {});
  await call('PATCH', '/api/settings', { brightness: 60 }).catch(() => {});
  await call('POST', '/api/_dev/theme', { preset: 0 }).catch(() => {});
  await call('POST', '/api/auth/logout', {}).catch(() => {});
  ws.close();
  chrome.kill();
  await sleep(300);
  try { rmSync(profile, { recursive: true, force: true }); } catch {}
}
console.log(`\n${passed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
