// The small part of PNG the screenshot tool needs: write an RGB565 frame as an 8-bit RGB image, and
// read back the images it wrote itself (no row filters).
import { crc32, deflateSync, inflateSync } from 'node:zlib';

const SIGNATURE = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);

function chunk(type, data) {
  const body = Buffer.concat([Buffer.from(type), data]);
  const out = Buffer.alloc(body.length + 8);
  out.writeUInt32BE(data.length, 0);
  body.copy(out, 4);
  out.writeUInt32BE(crc32(body), body.length + 4);
  return out;
}

export function encodePng({ width, height, pixels }) {
  const stride = width * 3 + 1;                       // each row starts with its filter byte, 0
  const rows = Buffer.alloc(stride * height);
  for (let i = 0; i < width * height; i++) {
    const colour = pixels.readUInt16LE(i * 2);
    const at = Math.floor(i / width) * stride + 1 + (i % width) * 3;
    rows[at] = (colour >> 11) << 3;
    rows[at + 1] = ((colour >> 5) & 0x3f) << 2;
    rows[at + 2] = (colour & 0x1f) << 3;
  }
  const header = Buffer.alloc(13);
  header.writeUInt32BE(width, 0);
  header.writeUInt32BE(height, 4);
  header.set([8, 2, 0, 0, 0], 8);                     // 8 bits per channel, RGB
  return Buffer.concat([SIGNATURE, chunk('IHDR', header), chunk('IDAT', deflateSync(rows)), chunk('IEND', Buffer.alloc(0))]);
}

export function decodePng(file) {
  const width = file.readUInt32BE(16), height = file.readUInt32BE(20);
  const data = [];
  for (let at = 8; at < file.length;) {
    const length = file.readUInt32BE(at);
    if (file.toString('latin1', at + 4, at + 8) === 'IDAT') data.push(file.subarray(at + 8, at + 8 + length));
    at += length + 12;
  }
  const rows = inflateSync(Buffer.concat(data));
  const rgb = Buffer.alloc(width * height * 3);
  for (let y = 0; y < height; y++) rows.copy(rgb, y * width * 3, y * (width * 3 + 1) + 1, (y + 1) * (width * 3 + 1));
  return { width, height, rgb };
}
