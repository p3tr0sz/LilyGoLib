// Another node of the mesh, for the simulator: makes packets of the public channel with node's own AES, so the app is checked
// against something that was not made of its own code. The formats are in docs/mesh-roadmap.md.
import { createCipheriv } from 'node:crypto';

const KEY = Buffer.from('d4f1bb3a20290759f0bcffabcf4e6901', 'hex');
const CHANNEL_HASH = 0x08, EVERYBODY = 0xffffffff;
const HOP_START = 3;

const field = (number, text) => {
  const bytes = Buffer.from(text);
  return Buffer.concat([Buffer.from([number << 3 | 2, ...varint(bytes.length)]), bytes]);
};
const varint = (value) => (value < 128 ? [value] : [value & 127 | 128, ...varint(value >> 7)]);
const u32 = (value) => {
  const bytes = Buffer.alloc(4);
  bytes.writeUInt32LE(value);
  return bytes;
};

export class OtherNode {
  #lastId = 1000;

  constructor(number, longName, shortName) {
    Object.assign(this, { number, longName, shortName });
  }

  text = (text) => this.#packet(1, field(2, text));

  names() {
    const id = `!${this.number.toString(16).padStart(8, '0')}`;
    return this.#packet(4, field(2, Buffer.concat([field(1, id), field(2, this.longName), field(3, this.shortName)])));
  }

  // A packet of somebody else, as this node passes it on. What is hidden in it does not matter: the sender knows its number.
  repeats = (from, id) => Buffer.concat([u32(EVERYBODY), u32(from), u32(id), Buffer.from([HOP_START << 5 | HOP_START - 1, CHANNEL_HASH, 0,
    this.number & 255]), Buffer.alloc(8)]);

  #packet(port, payload, hopLimit = HOP_START) {
    const id = u32(++this.#lastId), from = u32(this.number);
    const cipher = createCipheriv('aes-128-ctr', KEY, Buffer.concat([id, Buffer.alloc(4), from, Buffer.alloc(4)]));
    const hidden = cipher.update(Buffer.concat([Buffer.from([8, port]), payload, Buffer.from([0x48, 0])]));
    return Buffer.concat([u32(EVERYBODY), from, id, Buffer.from([HOP_START << 5 | hopLimit, CHANNEL_HASH, 0, this.number & 255]), hidden]);
  }
}
