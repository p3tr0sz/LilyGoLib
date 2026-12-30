#include "aes.h"

namespace mesh {

static constexpr size_t WORD = 4;

/* Times x in the field of AES. */
static constexpr uint8_t doubled(uint8_t value)
{
    return static_cast<uint8_t>((value << 1) ^ (value & 0x80 ? 0x1B : 0));
}

static constexpr uint8_t rotated(uint8_t value, int bits)
{
    return static_cast<uint8_t>((value << bits) | (value >> (8 - bits)));
}

static constexpr uint8_t product(uint8_t a, uint8_t b)
{
    uint8_t sum = 0;
    for (; b; b >>= 1, a = doubled(a)) {
        if (b & 1) sum ^= a;
    }
    return sum;
}

/* The field has 255 values besides 0, so value^254 times value is value^255, which is 1. 0 stays 0. */
static constexpr uint8_t inverse_of(uint8_t value)
{
    uint8_t power = value, result = 1;
    for (int exponent = 254; exponent; exponent >>= 1, power = product(power, power)) {
        if (exponent & 1) result = product(result, power);
    }
    return result;
}

/* As FIPS 197 defines it, 5.1.1. */
static constexpr std::array<uint8_t, 256> substitution_box()
{
    std::array<uint8_t, 256> box = {};
    for (size_t value = 0; value < box.size(); value++) {
        const uint8_t inverse = inverse_of(static_cast<uint8_t>(value));
        uint8_t result = 0x63 ^ inverse;
        for (int bits = 1; bits <= 4; bits++) result ^= rotated(inverse, bits);
        box[value] = result;
    }
    return box;
}

static constexpr std::array<uint8_t, 256> SUBSTITUTE = substitution_box();

static void add_key(AesBlock &block, const AesBlock &key)
{
    for (size_t i = 0; i < block.size(); i++) block[i] ^= key[i];
}

/* Each byte through the box, and row r of the four columns moved r to the left. */
static AesBlock substituted_and_shifted(const AesBlock &block)
{
    AesBlock result;
    for (size_t i = 0; i < block.size(); i++) result[i] = SUBSTITUTE[block[(i + WORD * (i % WORD)) % block.size()]];
    return result;
}

static void mix_columns(AesBlock &block)
{
    for (size_t column = 0; column < block.size(); column += WORD) {
        const uint8_t first = block[column];
        const uint8_t all = block[column] ^ block[column + 1] ^ block[column + 2] ^ block[column + 3];
        for (size_t row = 0; row < WORD; row++) {
            const uint8_t next = row + 1 < WORD ? block[column + row + 1] : first;
            block[column + row] ^= all ^ doubled(block[column + row] ^ next);
        }
    }
}

Aes::Aes(const uint8_t *key, size_t length) : rounds_(length / WORD + 6), round_keys_()
{
    uint8_t *const bytes = round_keys_[0].data();           /* all round keys follow each other */
    for (size_t i = 0; i < length; i++) bytes[i] = key[i];
    uint8_t round_constant = 1;
    for (size_t at = length; at < (rounds_ + 1) * sizeof(AesBlock); at += WORD) {
        std::array<uint8_t, WORD> word = { bytes[at - 4], bytes[at - 3], bytes[at - 2], bytes[at - 1] };
        if (at % length == 0) {
            word = { SUBSTITUTE[word[1]], SUBSTITUTE[word[2]], SUBSTITUTE[word[3]], SUBSTITUTE[word[0]] };
            word[0] ^= round_constant;
            round_constant = doubled(round_constant);
        } else if (length > 24 && at % length == 16) {
            for (uint8_t &byte : word) byte = SUBSTITUTE[byte];
        }
        for (size_t i = 0; i < WORD; i++) bytes[at + i] = bytes[at + i - length] ^ word[i];
    }
}

AesBlock Aes::encrypt(AesBlock block) const
{
    add_key(block, round_keys_[0]);
    for (size_t round = 1; round <= rounds_; round++) {
        block = substituted_and_shifted(block);
        if (round < rounds_) mix_columns(block);
        add_key(block, round_keys_[round]);
    }
    return block;
}

}   // namespace mesh
