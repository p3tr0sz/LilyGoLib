#!/usr/bin/env node
// The Mesh app in the simulator, with the packets of another node: they are heard and shown, stay when the app was closed, and
// the desktop does not get the radio meanwhile.
// Not in run_checks.sh: needs a simulator.
//
//   node apps/mesh/tests/mesh_screen_test.mjs <simulator binary> <port> [<folder for pictures>]
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { OtherNode } from './other_node.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SETTLED_MS = 1500;
const SENDS_THE_REST_MS = 11000;                    // SharedNode::FINISHES_WITHIN_MS and a little more
const CHANNELS_ROW = [250, 197], NODES_ROW = [250, 287], NAMES_ROW = [250, 375];
const SILENT_SWITCH = [430, 264];                   // with the page scrolled to its end
const FIRST_CHANNEL = [250, 144], WRITE_ROW = [250, 144], NEWEST_MESSAGE = [250, 270];
const WHO_IS_HERE = [250, 150], FIRST_NODE = [250, 350], IGNORE_SWITCH = [430, 144];

const checks = new Checks();
const anna = new OtherNode(0xa1b2c3d4, "Anna's node", 'ANNA');
const ben = new OtherNode(0x0badcafe, 'Ben on the hill', 'BEN');

async function hears(watch, packet, snr = 6) {
  const body = { data_b64: packet.toString('base64'), rssi: -87, snr };
  return (await (await watch.call('POST', '/api/_dev/lora', body)).json()).received;
}

async function changes(watch, name, act) {
  const before = await watch.picture(`${name} before`);
  await act();
  await sleep(SETTLED_MS);
  checks.check(name, !looksLike(await watch.picture(name), before), 'the screen is as before');
  const open = await watch.openApp();
  checks.check(`${name}, in Mesh`, open === 'Mesh', `open is: ${open || 'nothing'}`);
}

async function goesBack(watch) {
  await watch.swipe(40, 220, 470, 220);
  await sleep(SETTLED_MS);
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  checks.check('nobody hears a packet while the app is closed', !await hears(watch, anna.text('Too early')), 'it was received');
  await watch.launch('Mesh');
  await sleep(SETTLED_MS);
  checks.check('Mesh opens', await watch.openApp() === 'Mesh', await watch.openApp());

  await changes(watch, 'A message is counted', async () => {
    checks.check('a packet is heard', await hears(watch, anna.names()), 'it was not');
    await sleep(500);
    await hears(watch, anna.text('Hello from the other side of the valley, can anybody hear me?'));
    await sleep(500);
    await hears(watch, ben.text('Loud and clear'), -12);
  });
  await changes(watch, 'Channels opens the list', () => watch.tap(...CHANNELS_ROW));
  await changes(watch, 'The list changes with a message', () => hears(watch, anna.text('One more')));
  await goesBack(watch);
  const counted = await watch.picture('Three are new');
  await watch.tap(...CHANNELS_ROW);
  await sleep(SETTLED_MS);
  await changes(watch, 'A channel opens its page', () => watch.tap(...FIRST_CHANNEL));
  await goesBack(watch);
  await goesBack(watch);
  // No message came since, so only what was read can differ.
  checks.check('nothing is new any more', !looksLike(await watch.picture('Nothing is new'), counted), 'the first page is as before');
  await watch.tap(...CHANNELS_ROW);
  await sleep(SETTLED_MS);
  await changes(watch, 'The channel opens again', () => watch.tap(...FIRST_CHANNEL));
  await changes(watch, 'A message appears on it', () => hears(watch, ben.text('And another one')));
  await changes(watch, 'Write opens the page for typing', () => watch.tap(...WRITE_ROW));
  await goesBack(watch);
  const channel = await watch.picture('The channel');
  await changes(watch, 'A message opens its page', () => watch.tap(...NEWEST_MESSAGE));
  await goesBack(watch);
  checks.check('back leads to the channel', looksLike(await watch.picture('Back on the channel'), channel), 'another page');
  await goesBack(watch);
  await goesBack(watch);
  await changes(watch, 'My name opens its page', () => watch.tap(...NAMES_ROW));
  await goesBack(watch);
  await changes(watch, 'Nodes opens its page', () => watch.tap(...NODES_ROW));
  await changes(watch, 'Who is here says that it asked', () => watch.tap(...WHO_IS_HERE));
  await changes(watch, 'A node opens its page', () => watch.tap(...FIRST_NODE));
  await changes(watch, 'Ignore switches on', () => watch.tap(...IGNORE_SWITCH));
  await goesBack(watch);
  await goesBack(watch);
  await watch.swipe(490, 330, 490, 130);
  await sleep(SETTLED_MS);
  await changes(watch, 'Silent switches on', () => watch.tap(...SILENT_SWITCH));
  checks.check('Mesh is still open', await watch.openApp() === 'Mesh', await watch.openApp());
  await goesBack(watch);
  checks.check('Mesh closes', await watch.openApp() === '', await watch.openApp());
  await sleep(SENDS_THE_REST_MS);
  checks.check('the radio is off a while later', !await hears(watch, anna.text('Too late')), 'it was received');

  await watch.launch('Mesh');
  await sleep(SETTLED_MS);
  await watch.picture('Opened again');
  await goesBack(watch);
});
checks.exit();
