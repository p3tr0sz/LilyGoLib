#!/usr/bin/env node
// The Authenticator on the watch says so when it does not delete an account, as when accounts.tsv has a line that would be
// lost, and says nothing when it does.
// Not in run_checks.sh: needs a simulator.
//
//   node tools/authenticator_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { Checks, looksLike, makeCard, sleep, withWatchOn } from './fresh_watch.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const OPENS_MS = 1500, SHOWS_MS = 500, MESSAGE_GOES_MS = 2500;
const DELETE = [421, 157];                              // of the only account
const WIDTH = 502, BELOW_THE_ACCOUNT = 280;             // where a message comes; the code above it changes each second
const ACCOUNT = 'Bank\tme\tGEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ\t6\t30\n';

const checks = new Checks();
const card = makeCard(), folder = join(card, 'sim_sd/totp'), file = join(folder, 'accounts.tsv');
const below = async (watch, name) => (await watch.picture(name)).subarray(BELOW_THE_ACCOUNT * WIDTH * 2);

try {
  mkdirSync(folder, { recursive: true });
  writeFileSync(file, `${ACCOUNT}no account\n`);
  await withWatchOn(card, { program, port, pictures }, async (watch) => {
    await watch.wake();
    await watch.launch('Authenticator');
    await sleep(OPENS_MS);
    const before = await below(watch, 'before');
    await watch.tap(...DELETE);
    await sleep(SHOWS_MS);
    checks.check('it says that the account was not deleted', !looksLike(before, await below(watch, 'refused')), 'nothing is shown');
    checks.check('...and it was not', readFileSync(file, 'utf8') === `${ACCOUNT}no account\n`, 'the file has changed');
    await sleep(MESSAGE_GOES_MS);
    checks.check('the message goes by itself', looksLike(before, await below(watch, 'later')), 'it is still there');

    writeFileSync(file, ACCOUNT);
    await watch.tap(...DELETE);
    await sleep(SHOWS_MS);
    checks.check('it deletes the account', readFileSync(file, 'utf8') === '', 'it is still in the file');
    checks.check('...without a message', looksLike(before, await below(watch, 'deleted')), 'something is shown');
    watch.mustRun();
  });
} finally {
  rmSync(card, { recursive: true, force: true });
}
checks.exit();
