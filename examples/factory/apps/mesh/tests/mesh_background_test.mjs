#!/usr/bin/env node
// Mesh with "Keep listening" in the simulator: the watch hears and tells of messages while the app is closed, but not while
// another app has the LoRa radio.
// Not in run_checks.sh: needs a simulator.
//
//   node apps/mesh/tests/mesh_background_test.mjs <simulator binary> <port> [<folder for pictures>]
import { Checks, looksLike, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { OtherNode } from './other_node.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const SETTLED_MS = 1500;
const LISTENS_AGAIN_MS = 4000;                      // BackgroundMesh::RESUMES_AFTER_MS and a little more
const KEEP_LISTENING_SWITCH = [430, 95];           // with the page scrolled to its end
const CLOSE_MESSAGE = [250, 300];
const CHANNELS_ROW = [250, 197], FIRST_CHANNEL = [250, 144];

const checks = new Checks();
const anna = new OtherNode(0xa1b2c3d4, "Anna's node", 'ANNA');

async function hears(watch, packet) {
  const body = { data_b64: packet.toString('base64'), rssi: -87, snr: 6 };
  const { received } = await (await watch.call('POST', '/api/_dev/lora', body)).json();
  await sleep(500);
  return received;
}

const told = async (watch) => (await (await watch.call('GET', '/api/notify')).json()).items.map(({ title, body }) => `${title}: ${body}`);

async function goesBack(watch) {
  await watch.swipe(40, 220, 470, 220);
  await sleep(SETTLED_MS);
}

await withFreshWatch({ program, port, pictures }, async (watch) => {
  await watch.launch('Mesh');
  await sleep(SETTLED_MS);
  await hears(watch, anna.names());
  await watch.swipe(490, 330, 490, 130);
  await sleep(SETTLED_MS);
  await watch.tap(...KEEP_LISTENING_SWITCH);
  await sleep(SETTLED_MS);
  await watch.picture('Keep listening is on');
  await hears(watch, anna.text('You see this one'));
  checks.check('a message is no news to who looks at the app', (await told(watch)).length === 0, await told(watch));
  await goesBack(watch);
  await sleep(LISTENS_AGAIN_MS);

  checks.check('it listens while the app is closed', await hears(watch, anna.text('Are you there?')), 'it does not');
  await sleep(SETTLED_MS);
  await watch.picture('A message without the app');
  checks.check('the watch tells of the message', (await told(watch))[0] === "Anna's node: Are you there?", await told(watch));
  await hears(watch, anna.text('Two'));
  await hears(watch, anna.text('Three'));
  checks.check('others wait until that one is closed', (await told(watch)).length === 1, await told(watch));
  await watch.tap(...CLOSE_MESSAGE);
  await sleep(SETTLED_MS);
  checks.check('then they come as one', (await told(watch))[0] === "2 new messages: Anna's node: Three", await told(watch));
  await watch.picture('Two messages as one');
  await watch.tap(...CLOSE_MESSAGE);
  await sleep(SETTLED_MS);

  await watch.launch('LoRa Hub');
  await sleep(LISTENS_AGAIN_MS);
  checks.check('LoRa Hub opens', await watch.openApp() === 'LoRa Hub', await watch.openApp());
  checks.check('it does not listen meanwhile', !await hears(watch, anna.text('Not for LoRa Hub')), 'it does');
  await goesBack(watch);
  await sleep(LISTENS_AGAIN_MS);
  checks.check('it goes on afterwards', await hears(watch, anna.text('Back again?')), 'it does not');

  await sleep(SETTLED_MS);
  await watch.tap(...CLOSE_MESSAGE);
  await sleep(SETTLED_MS);
  await watch.launch('Mesh');
  await sleep(SETTLED_MS);
  checks.check('Mesh opens and takes the radio', await watch.openApp() === 'Mesh', await watch.openApp());
  const counted = await watch.picture('Mesh counts them all');
  await watch.tap(...CHANNELS_ROW);
  await sleep(SETTLED_MS);
  await watch.tap(...FIRST_CHANNEL);
  await sleep(SETTLED_MS);
  await watch.picture('And shows them');
  for (let i = 0; i < 2; i++) await goesBack(watch);
  checks.check('what was heard without the app is new until then', !looksLike(await watch.picture('Nothing is new'), counted), 'no change');
});
checks.exit();
