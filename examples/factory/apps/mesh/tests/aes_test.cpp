#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  aes_test.cpp
 * @brief The examples of FIPS 197, appendix C.
 */
#include "apps/mesh/domain/aes.h"

#include "hex.h"
#include "tools/host_test.h"

#include <algorithm>

using namespace mesh;

static AesBlock block_of(const char *hex)
{
    AesBlock block;
    const std::vector<uint8_t> bytes = bytes_of(hex);
    std::copy_n(bytes.begin(), block.size(), block.begin());
    return block;
}

static AesBlock encrypted(const char *key, const char *plain)
{
    const std::vector<uint8_t> bytes = bytes_of(key);
    return Aes(bytes.data(), bytes.size()).encrypt(block_of(plain));
}

TEST(mesh_aes_with_16_bytes_is_as_in_the_standard)
{
    EXPECT_TRUE(encrypted("000102030405060708090a0b0c0d0e0f", "00112233445566778899aabbccddeeff")
                == block_of("69c4e0d86a7b0430d8cdb78070b4c55a"));
}

TEST(mesh_aes_with_32_bytes_is_as_in_the_standard)
{
    EXPECT_TRUE(encrypted("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", "00112233445566778899aabbccddeeff")
                == block_of("8ea2b7ca516745bfeafc49904b496089"));
}
#endif
