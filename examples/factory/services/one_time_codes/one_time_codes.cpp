#include "one_time_codes.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#define TOTP_SECRET_MAX 128             /* longest decoded secret, bytes */

/* ---------------------------------------------------------------- SHA-1 (RFC 3174) */

typedef struct { uint32_t h[5]; uint64_t len; uint8_t buf[64]; size_t n; } sha1_ctx;

static inline uint32_t rol(uint32_t v, int b) { return (v << b) | (v >> (32 - b)); }

static void sha1_block(sha1_ctx *c, const uint8_t *p)
{
    uint32_t w[80];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = c->h[0], b = c->h[1], d = c->h[2], e = c->h[3], f = c->h[4];
    for (int i = 0; i < 80; i++) {
        uint32_t k, t;
        if (i < 20)      { t = (b & d) | (~b & e);           k = 0x5A827999; }
        else if (i < 40) { t = b ^ d ^ e;                    k = 0x6ED9EBA1; }
        else if (i < 60) { t = (b & d) | (b & e) | (d & e);  k = 0x8F1BBCDC; }
        else             { t = b ^ d ^ e;                    k = 0xCA62C1D6; }
        uint32_t tmp = rol(a, 5) + t + f + k + w[i];
        f = e; e = d; d = rol(b, 30); b = a; a = tmp;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += d; c->h[3] += e; c->h[4] += f;
}

static void sha1_init(sha1_ctx *c)
{
    c->h[0] = 0x67452301; c->h[1] = 0xEFCDAB89; c->h[2] = 0x98BADCFE;
    c->h[3] = 0x10325476; c->h[4] = 0xC3D2E1F0; c->len = 0; c->n = 0;
}

static void sha1_update(sha1_ctx *c, const uint8_t *p, size_t len)
{
    c->len += len;
    while (len) {
        size_t take = 64 - c->n;
        if (take > len) take = len;
        memcpy(c->buf + c->n, p, take);
        c->n += take; p += take; len -= take;
        if (c->n == 64) { sha1_block(c, c->buf); c->n = 0; }
    }
}

static void sha1_final(sha1_ctx *c, uint8_t out[20])
{
    uint64_t bits = c->len * 8;
    uint8_t pad = 0x80;
    sha1_update(c, &pad, 1);
    uint8_t zero = 0;
    while (c->n != 56) sha1_update(c, &zero, 1);
    uint8_t lenb[8];
    for (int i = 0; i < 8; i++) lenb[i] = (uint8_t)(bits >> (56 - i * 8));
    sha1_update(c, lenb, 8);
    for (int i = 0; i < 5; i++) {
        out[i * 4] = (uint8_t)(c->h[i] >> 24); out[i * 4 + 1] = (uint8_t)(c->h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(c->h[i] >> 8); out[i * 4 + 3] = (uint8_t)c->h[i];
    }
}

static void hmac_sha1(const uint8_t *key, size_t keylen, const uint8_t *msg, size_t msglen, uint8_t out[20])
{
    uint8_t k[64] = {0};
    if (keylen > 64) { sha1_ctx c; sha1_init(&c); sha1_update(&c, key, keylen); sha1_final(&c, k); }
    else memcpy(k, key, keylen);
    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; i++) { ipad[i] = k[i] ^ 0x36; opad[i] = k[i] ^ 0x5C; }
    uint8_t inner[20];
    sha1_ctx c;
    sha1_init(&c); sha1_update(&c, ipad, 64); sha1_update(&c, msg, msglen); sha1_final(&c, inner);
    sha1_init(&c); sha1_update(&c, opad, 64); sha1_update(&c, inner, 20); sha1_final(&c, out);
}

/* ---------------------------------------------------------------- Base32 (RFC 4648) */

bool base32_decode(const std::string &in, std::string &out)
{
    out.clear();
    uint32_t v = 0;
    int bits = 0;
    for (char ch : in) {
        if (ch == '=' || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '-') continue;
        int d;
        if (ch >= 'A' && ch <= 'Z') d = ch - 'A';
        else if (ch >= 'a' && ch <= 'z') d = ch - 'a';
        else if (ch >= '2' && ch <= '7') d = ch - '2' + 26;
        else return false;
        v = (v << 5) | (uint32_t)d;
        bits += 5;
        if (bits >= 8) { bits -= 8; out += (char)((v >> bits) & 0xFF); if (out.size() > TOTP_SECRET_MAX) return false; }
    }
    return !out.empty();
}

/* ---------------------------------------------------------------- HOTP / TOTP */

bool totp_code(const std::string &secret_b32, long long epoch, int digits, int period, char *out)
{
    if (digits < 6 || digits > 8 || period < 1) return false;
    std::string key;
    if (!base32_decode(secret_b32, key)) return false;
    long long counter = epoch / period;
    if (counter < 0) counter = 0;
    uint8_t msg[8];
    for (int i = 7; i >= 0; i--) { msg[i] = (uint8_t)(counter & 0xFF); counter >>= 8; }
    uint8_t mac[20];
    hmac_sha1((const uint8_t *)key.data(), key.size(), msg, 8, mac);
    int off = mac[19] & 0x0F;
    uint32_t bin = ((uint32_t)(mac[off] & 0x7F) << 24) | ((uint32_t)mac[off + 1] << 16) |
                   ((uint32_t)mac[off + 2] << 8) | mac[off + 3];
    uint32_t mod = 1;
    for (int i = 0; i < digits; i++) mod *= 10;
    snprintf(out, digits + 1, "%0*u", digits, bin % mod);
    return true;
}
