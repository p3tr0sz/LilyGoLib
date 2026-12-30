#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  packet_cipher_test.cpp
 * @brief Bytes of the Meshtastic test programs, and some of openssl with the key of the public channel.
 */
#include "apps/mesh/domain/packet_cipher.h"

#include "hex.h"
#include "tools/host_test.h"

#include <algorithm>

using namespace mesh;

static ChannelKey key_of(const char *hex)
{
    ChannelKey key = {};
    const std::vector<uint8_t> bytes = bytes_of(hex);
    std::copy(bytes.begin(), bytes.end(), key.bytes.begin());
    key.length = bytes.size();
    return key;
}

TEST(mesh_cipher_hides_a_packet_of_the_public_channel_as_openssl_does)
{
    std::vector<uint8_t> bytes = bytes_of("08011204746573744800");
    encrypt_or_decrypt(public_channel().key, 0x929, 0x13b2d662, bytes.data(), bytes.size());
    EXPECT_TRUE(bytes == bytes_of("46f2ecd0b02ac4cf2be5"));
}

TEST(mesh_cipher_goes_on_with_the_next_block)
{
    std::vector<uint8_t> bytes(40, 'a');
    encrypt_or_decrypt(public_channel().key, 0x929, 0x13b2d662, bytes.data(), bytes.size());
    EXPECT_TRUE(bytes == bytes_of("2f929fb5a52ed6da02847753fc8537fdc6cc23654c87412f5af649470c4be3795c97304afbb3388a"));
}

TEST(mesh_cipher_twice_gives_back_what_was_there)
{
    const ChannelKey keys[] = { public_channel().key, key_of("776beff2851db06f4c8a0542c8696f6c6a81af1eec96b4d37fc1d689e6c1c104") };
    for (const ChannelKey &key : keys) {
        for (const size_t size : { 0, 1, 15, 16, 17, 239 }) {
            std::vector<uint8_t> bytes(size, 0x5A);
            encrypt_or_decrypt(key, 7, 8, bytes.data(), size);
            if (size > 4) EXPECT_FALSE(bytes == std::vector<uint8_t>(size, 0x5A));
            encrypt_or_decrypt(key, 7, 8, bytes.data(), size);
            EXPECT_TRUE(bytes == std::vector<uint8_t>(size, 0x5A));
        }
    }
}
#endif
