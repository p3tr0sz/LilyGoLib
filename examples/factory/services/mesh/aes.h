/**
 * @file  aes.h
 * @brief AES (FIPS 197) with a key of 16 or 32 bytes, one block at a time and only encrypting: all that counter mode needs. Computed
 *        here, so the watch, the simulator and the tests give the same.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mesh {

typedef std::array<uint8_t, 16> AesBlock;

class Aes {
public:
    /* `length`: 16 or 32. */
    Aes(const uint8_t *key, size_t length);

    AesBlock encrypt(AesBlock block) const;

private:
    static constexpr size_t MOST_ROUNDS = 14;

    size_t rounds_;
    std::array<AesBlock, MOST_ROUNDS + 1> round_keys_;
};

}   // namespace mesh
