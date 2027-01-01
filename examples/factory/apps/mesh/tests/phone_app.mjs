// The Meshtastic app on a phone, for the simulator: speaks its protocol over TCP with an encoder of its own, so the watch is checked
// against something that was not made of its own code. The formats are in docs/next-step-mesh-phone-pairing.md.
import { connect } from 'node:net';
import { sleep } from '../../../tools/fresh_watch.mjs';

export const ONLY_SETTINGS = 69420, ONLY_NODES = 69421, EVERYBODY = 0xffffffff;
const VARINT = 0, FIXED64 = 1, BYTES = 2, FIXED32 = 5;
const TEXT_PORT = 1, ROUTING_PORT = 5, ADMIN_PORT = 6;
const KINDS = { 2: 'packet', 3: 'myInfo', 4: 'node', 5: 'config', 7: 'complete', 9: 'moduleConfig', 10: 'channel', 11: 'queueStatus', 13: 'metadata' };

const varint = (value) => (value < 128 ? [value] : [value % 128 + 128, ...varint(Math.floor(value / 128))]);
const number = (field, value) => Buffer.from([...varint(field * 8 + VARINT), ...varint(value)]);
const fixed = (field, value) => {
  const bytes = Buffer.alloc(4);
  bytes.writeUInt32LE(value);
  return Buffer.concat([Buffer.from(varint(field * 8 + FIXED32)), bytes]);
};
const bytes = (field, value) => Buffer.concat([Buffer.from([...varint(field * 8 + BYTES), ...varint(Buffer.byteLength(value))]), Buffer.from(value)]);

// The fields of a message by their numbers; of a field that comes again the last one.
export function fieldsOf(message) {
  const fields = {};
  let at = 0;
  const take = () => {
    let value = 0;
    for (let factor = 1; ; factor *= 128) {
      if (at >= message.length) throw new Error(`cut off: ${message.toString('hex')}`);
      const byte = message[at++];
      value += (byte & 127) * factor;
      if (byte < 128) return value;
    }
  };
  while (at < message.length) {
    const tag = take(), field = Math.floor(tag / 8), type = tag % 8;
    if (type === VARINT) fields[field] = take();
    else if (type === FIXED32) fields[field] = message.readUInt32LE((at += 4) - 4);
    else if (type === FIXED64) fields[field] = message.readBigUInt64LE((at += 8) - 8);
    else if (type === BYTES) {
      const length = take();
      if (at + length > message.length) throw new Error(`cut off: ${message.toString('hex')}`);
      fields[field] = message.subarray(at, at += length);
    } else throw new Error(`no such type: ${type}`);
  }
  return fields;
}

export class PhoneApp {
  heard = [];                                          // all the watch said: {kind, value}, value as its fields or a number
  isClosed = false;
  #socket;
  #rest = Buffer.alloc(0);

  static async connectTo(port) {
    const app = new PhoneApp();
    app.#socket = connect({ port, host: '127.0.0.1' });
    app.#socket.on('data', (data) => app.#take(data));
    app.#socket.on('close', () => { app.isClosed = true; });
    await new Promise((done, failed) => { app.#socket.once('connect', done); app.#socket.once('error', failed); });
    app.#socket.on('error', () => { app.isClosed = true; });
    return app;
  }

  #take(data) {
    this.#rest = Buffer.concat([this.#rest, data]);
    while (this.#rest.length >= 4) {
      if (this.#rest[0] !== 0x94 || this.#rest[1] !== 0xc3) throw new Error(`no frame: ${this.#rest.toString('hex', 0, 8)}`);
      const end = 4 + this.#rest.readUInt16BE(2);
      if (this.#rest.length < end) return;
      const { 1: count, ...said } = fieldsOf(this.#rest.subarray(4, end));
      const [[field, value]] = Object.entries(said);
      this.heard.push({ count, kind: KINDS[field], value: Buffer.isBuffer(value) ? fieldsOf(value) : value });
      this.#rest = this.#rest.subarray(end);
    }
  }

  writeRaw = (data) => this.#socket.write(data);
  write(message) {
    this.writeRaw(Buffer.concat([Buffer.from([0x94, 0xc3, message.length >> 8, message.length & 255]), message]));
  }
  close = () => this.#socket.destroy();

  heartbeat = () => this.write(bytes(7, number(1, 12345)));
  wants = (id) => this.write(number(3, id));
  goodbye = () => this.write(number(4, 1));
  sendText = (id, text, to = EVERYBODY) => this.#packet(to, id, TEXT_PORT, text);
  setTime = (id, utc) => this.#admin(id, fixed(43, utc));
  setNames = (id, longName, shortName) => this.#admin(id, bytes(32, Buffer.concat([bytes(2, longName), bytes(3, shortName)])));
  setRegion = (id, region) => this.#admin(id, bytes(34, bytes(6, number(7, region))));
  ignore = (id, node) => this.#admin(id, number(47, node));

  #admin = (id, message) => this.#packet(this.number, id, ADMIN_PORT, message);
  #packet(to, id, port, payload) {
    const data = Buffer.concat([number(1, port), bytes(2, payload)]);
    this.write(bytes(1, Buffer.concat([fixed(1, this.number), fixed(2, to), bytes(4, data), fixed(6, id), number(10, 1)])));
  }

  // The first thing it says from `since` on that fits, or undefined after a while.
  async waitFor(fits, { since = 0, ms = 5000 } = {}) {
    for (const end = Date.now() + ms; ;) {
      const found = this.heard.slice(since).find(fits);
      if (found || Date.now() > end) return found;
      await sleep(20);
    }
  }

  // As the app does it. Returns what was said, without the answers to the heartbeats.
  async greet() {
    this.heartbeat();
    this.wants(ONLY_SETTINGS);
    await this.#complete(ONLY_SETTINGS);
    this.number = this.heard.find(({ kind }) => kind === 'myInfo').value[1];
    this.heartbeat();
    this.wants(ONLY_NODES);
    await this.#complete(ONLY_NODES);
    return this.heard.filter(({ kind }) => kind !== 'queueStatus');
  }
  async #complete(id) {
    if (!await this.waitFor(({ kind, value }) => kind === 'complete' && value === id)) throw new Error(`no end of ${id}`);
  }

  outcomeOf = (id, options) => this.waitFor(({ kind, value }) => {
    if (kind !== 'packet') return false;
    const { 1: port, 6: answers } = fieldsOf(value[4]);
    return port === ROUTING_PORT && answers === id;
  }, options).then((said) => said && fieldsOf(fieldsOf(said.value[4])[2])[3]);

  texts = () => this.heard.filter(({ kind, value }) => kind === 'packet' && fieldsOf(value[4])[1] === TEXT_PORT)
    .map(({ value }) => ({ from: value[1], id: value[6], at: value[7], text: fieldsOf(value[4])[2].toString() }));
  nodes = () => new Map(this.heard.filter(({ kind }) => kind === 'node').map(({ value }) => [value[1], value]));
}

export const longNameOf = (node) => node?.[2] && fieldsOf(node[2])[2]?.toString();
