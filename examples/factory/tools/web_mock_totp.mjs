// The codes of the Authenticator for web_mock_device.mjs (RFC 6238), as web_tool_totp.cpp computes and checks them.
import { createHmac } from 'node:crypto';

const TOTP_FIELD_MAX = 64, TOTP_SECRET_MAX = 128;

export function base32Decode(s) {                         // RFC 4648, case-insensitive; null on illegal char
  let bits = 0, val = 0; const out = [];
  for (const ch of s) {
    if ('= -\t\r\n'.includes(ch)) continue;
    const c = ch.toUpperCase();
    let d;
    if (c >= 'A' && c <= 'Z') d = c.charCodeAt(0) - 65;
    else if (c >= '2' && c <= '7') d = c.charCodeAt(0) - 50 + 26;
    else return null;
    val = (val << 5) | d; bits += 5;
    if (bits >= 8) { bits -= 8; out.push((val >> bits) & 0xFF); if (out.length > TOTP_SECRET_MAX) return null; }
  }
  return out.length ? Buffer.from(out) : null;
}
export function totpCode(secretB32, epoch, digits, period) {
  if (digits < 6 || digits > 8 || period < 1) return null;
  const key = base32Decode(secretB32);
  if (!key) return null;
  let counter = Math.floor(epoch / period);
  if (counter < 0) counter = 0;
  const msg = Buffer.alloc(8); msg.writeBigUInt64BE(BigInt(counter));
  const mac = createHmac('sha1', key).update(msg).digest();
  const off = mac[19] & 0x0f;
  const bin = ((mac[off] & 0x7f) * 0x1000000) + (mac[off + 1] << 16) + (mac[off + 2] << 8) + mac[off + 3];
  return String(bin % 10 ** digits).padStart(digits, '0');
}
export const totpNormSecret = (s) => [...(s || '')].filter((c) => c !== ' ' && c !== '-' && c !== '=').join('').toUpperCase();
export const totpFieldOk = (s) => s.length <= TOTP_FIELD_MAX && ![...s].some((c) => c === '\t' || c === '\n' || c === '\r' || c.charCodeAt(0) < 0x20);
