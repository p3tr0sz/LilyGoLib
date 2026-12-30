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

/* Walks through the field with a generator and its inverse, so each value meets the one it is the inverse of. */
static constexpr std::array<uint8_t, 256> substitution_box()
{
    std::array<uint8_t, 256> box = {};
    uint8_t value = 1, inverse = 1;
    do {
        value = static_cast<uint8_t>(value ^ doubled(value));                       /* times 3 */
        inverse = static_cast<uint8_t>(inverse ^ (inverse << 1));                   /* divided by 3 */
        inverse = static_cast<uint8_t>(inverse ^ (inverse << 2));
        inverse = static_cast<uint8_t>(inverse ^ (inverse << 4));
        if (inverse & 0x80) inverse ^= 0x09;
        box[value] = static_cast<uint8_t>(inverse ^ rotated(inverse, 1) ^ rotated(inverse, 2) ^ rotated(inverse, 3)
                                          ^ rotated(inverse, 4) ^ 0x63);
    } while (value != 1);
    box[0] = 0x63;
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
