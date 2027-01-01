#!/usr/bin/env node
// The link of Mesh to the app on a phone, in the simulator: connects as the app does, reads nodes and messages, writes, and misbehaves.
// Not in run_checks.sh: needs a simulator.
//
//   node apps/mesh/tests/mesh_phone_test.mjs <simulator binary> <port> [<folder for pictures>]     also takes the port after that one
import { Checks, sleep, withFreshWatch } from '../../../tools/fresh_watch.mjs';
import { OtherNode } from './other_node.mjs';
import { PhoneApp, fieldsOf, longNameOf } from './phone_app.mjs';

const [program, port, pictures = null] = process.argv.slice(2);
const phonePort = +port + 1;
const SETTLED_MS = 1500, OPENS_MS = 4000;
const ON_AIR_MS = 8000;                                // waiting for a free channel, and 300 ms on air
const CLOSE_MESSAGE = [250, 300];
const NO_ERROR = 0, NOT_ALLOWED = 33, EU_868 = 3;

const checks = new Checks();
const anna = new OtherNode(0xa1b2c3d4, "Anna's node", 'ANNA'), ben = new OtherNode(0xb0b0b0b0, 'Ben', 'BEN');

async function hears(watch, packet) {
  const { received } = await (await watch.call('POST', '/api/_dev/lora', { data_b64: packet.toString('base64'), rssi: -87, snr: 6 })).json();
  await sleep(300);
  return received;
}

async function connectsAndReads(watch) {
  const app = await PhoneApp.connectTo(phonePort);
  const said = await app.greet();
  const kinds = said.map(({ kind }) => kind);
  checks.check('settings come in the order of the app', kinds.slice(0, 4).join() === 'myInfo,node,metadata,channel', kinds.join());
  checks.check('every heartbeat is answered', app.heard.filter(({ kind }) => kind === 'queueStatus').length === 2, kinds.join());
  checks.check('each message has the next number', app.heard.every(({ count }, i) => count === i + 1), app.heard.map(({ count }) => count).join());
  const version = said.find(({ kind }) => kind === 'metadata').value[1].toString();
  checks.check('the version is new enough for the app', /^2\.7\.\d+\.\w+$/.test(version), version);
  checks.check('the app sees the nodes', longNameOf(app.nodes().get(anna.number)) === "Anna's node", [...app.nodes().keys()]);
  await app.waitFor(({ kind }) => kind === 'packet');
  const [text] = app.texts();
  checks.check('the app sees the messages of before', text?.text === 'Before the phone' && text.from === anna.number, app.texts());
  checks.check('with their time in UTC', Math.abs(text?.at - Date.now() / 1000) < 120, text?.at);
  return app;
}

async function exchangesTexts(watch, app) {
  await hears(watch, ben.text('While it is connected'));
  await app.waitFor(({ value }) => value[1] === ben.number);
  await sleep(200);
  checks.check('a new message comes at once', app.texts().some(({ text }) => text === 'While it is connected'), app.texts());

  app.sendText(7001, 'Typed on the phone');
  checks.check('a text that is on its way has no outcome yet', await app.outcomeOf(7001, { ms: ON_AIR_MS }) === undefined, 'it has');
  await hears(watch, anna.repeats(app.number, 7001));
  checks.check('the app hears that another node passed it on', await app.outcomeOf(7001) === NO_ERROR, 'it does not');
  app.sendText(7002, 'Private', anna.number);
  checks.check('a direct message is refused', await app.outcomeOf(7002) === NOT_ALLOWED, await app.outcomeOf(7002));
}

async function changesSettings(app) {
  app.setTime(7101, Math.floor(Date.now() / 1000));
  checks.check('the app sets the clock', await app.outcomeOf(7101) === NO_ERROR, await app.outcomeOf(7101));
  app.setNames(7102, 'Named by phone', 'PHON');
  checks.check('the app changes the names', await app.outcomeOf(7102) === NO_ERROR
    && await app.waitFor(({ kind, value }) => kind === 'node' && longNameOf(value) === 'Named by phone'), 'it does not');
  const since = app.heard.length;
  app.setRegion(7103, 1);
  checks.check('another region is refused', await app.outcomeOf(7103) === NOT_ALLOWED, await app.outcomeOf(7103));
  const config = await app.waitFor(({ kind }) => kind === 'config', { since });
  checks.check('and the app is told the one there is', config && fieldsOf(config.value[6])[7] === EU_868, config);
  app.ignore(7104, ben.number);
  checks.check('the app ignores a node', await app.outcomeOf(7104) === NO_ERROR
    && await app.waitFor(({ kind, value }) => kind === 'node' && value[1] === ben.number && value[11] === 1), 'it does not');
}

async function misbehaves(watch) {
  const app = await PhoneApp.connectTo(phonePort);
  for (let i = 0; i < 200; i++) app.writeRaw(Buffer.from(Array.from({ length: 997 }, () => Math.random() * 256)));
  app.writeRaw(Buffer.from([0x94, 0xc3, 0xff, 0xff]));
  for (let i = 0; i < 5000; i++) app.heartbeat();
  await sleep(SETTLED_MS);
  watch.mustRun();
  checks.check('noise and a flood do no harm', (await watch.call('GET', '/api/_dev/resources')).ok, 'no answer');
  const next = await PhoneApp.connectTo(phonePort);
  await next.greet();
  await sleep(200);
  checks.check('the next connection takes the place of the old one', app.isClosed && !next.isClosed, 'it does not');
  next.goodbye();
  await sleep(300);
  checks.check('a goodbye ends the connection', next.isClosed, 'it does not');
}

async function givesWay(watch) {
  const app = await PhoneApp.connectTo(phonePort);
  await app.greet();
  checks.check('the watch told of the messages too', (await (await watch.call('GET', '/api/notify')).json()).items.length > 0, 'it did not');
  for (let i = 0; i < 2; i++) {                         // the first one, and those that waited behind it as one
    await watch.tap(...CLOSE_MESSAGE);
    await sleep(SETTLED_MS);
  }
  await watch.launch('Mesh');
  await sleep(SETTLED_MS);
  checks.check('the link goes on when Mesh opens', !app.isClosed, 'it ended');
  await watch.picture('Mesh with a phone');
  await watch.swipe(40, 220, 470, 220);
  await sleep(SETTLED_MS);
  checks.check('and when it closes', !app.isClosed, 'it ended');
  await watch.launch('LoRa Hub');
  await sleep(OPENS_MS);
  checks.check('LoRa Hub gets the radio', await watch.openApp() === 'LoRa Hub', await watch.openApp());
  checks.check('the link ends without a node', app.isClosed, 'it goes on');
}

await withFreshWatch({ program, port, pictures, environment: { TWATCH_SIM_MESH_PHONE: phonePort } }, async (watch) => {
  await sleep(OPENS_MS);
  checks.check('the node listens for the phone without the app', await hears(watch, anna.names()), 'it does not');
  await hears(watch, anna.text('Before the phone'));
  const app = await connectsAndReads(watch);
  await exchangesTexts(watch, app);
  await changesSettings(app);
  await misbehaves(watch);
  await givesWay(watch);
});
checks.exit();
