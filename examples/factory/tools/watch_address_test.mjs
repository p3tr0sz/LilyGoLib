// Tests of watch_address.mjs: no script asks a watch for anything before it was told which. Run by run_checks.sh.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { readdirSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { test } from 'node:test';
import { addressFrom } from './watch_address.mjs';

const TOOLS = dirname(fileURLToPath(import.meta.url));
const CARD = ['--dl', join(TOOLS, 'no_such_folder'), '--out', join(TOOLS, 'no_such_folder')];
// What a script needs besides an address, so that nothing else ends it.
const ARGUMENTS = {
  'app_screenshots.mjs': ['take', ...CARD], 'soak_test.mjs': ['--dev-pin'], 'web_api_test.mjs': ['--dev-pin'],
  'web_boot_probe.mjs': ['--dev-pin'], 'web_desktop_test.mjs': CARD, 'web_ui_test.mjs': [],
};
// Loaded before the script: a request ends it with another status.
const NO_REQUESTS = 'data:text/javascript,globalThis.fetch = () => { console.error("a request"); process.exit(99); };';

const run = (script, args) => spawnSync(process.execPath, ['--import', NO_REQUESTS, join(TOOLS, script), ...args], { encoding: 'utf8' });
function assertRefuses(script, args, option) {
  const { status, stderr } = run(script, args);
  assert.deepEqual([status, stderr.split(' <')[0]], [2, `pass ${option}`], stderr);
}

test('an address is taken without a slash at its end', () => {
  assert.equal(addressFrom(['--pin', '1', '--url', 'http://localhost:8285/']), 'http://localhost:8285');
  assert.equal(addressFrom(['--release', 'https://192.168.1.50'], '--release'), 'https://192.168.1.50');
});

for (const [script, args] of Object.entries(ARGUMENTS)) {
  test(`${script} without a usable --url ends before any request`, () => {
    for (const url of [[], ['--url'], ['--url', '--dev-pin'], ['--url', 'localhost:8285'], ['--url', 'http://'], ['--url', '']]) {
      assertRefuses(script, [...args, ...url], '--url');
    }
  });
}

test('with an address a script does ask the watch', () => {
  assert.equal(run('web_api_test.mjs', ['--url', 'http://localhost:1']).status, 99);
});

test('web_desktop_test.mjs wants the release server too', () => {
  assertRefuses('web_desktop_test.mjs', [...CARD, '--url', 'http://localhost:1'], '--release');
});

test('every script that takes an address is tried here, and none has a default', () => {
  const scripts = readdirSync(TOOLS).filter((name) => name.endsWith('.mjs') && !name.startsWith('watch_address'));
  const text = (name) => readFileSync(join(TOOLS, name), 'utf8');
  assert.deepEqual(scripts.filter((name) => text(name).includes('addressFrom(')).sort(), Object.keys(ARGUMENTS).sort());
  assert.deepEqual(scripts.filter((name) => /['"]--\w+['"],\s*['"`]https?:/.test(text(name))), []);
});
