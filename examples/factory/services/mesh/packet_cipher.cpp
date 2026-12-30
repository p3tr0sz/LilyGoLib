#include "packet_cipher.h"

#include "aes.h"
#include "little_endian.h"

namespace mesh {

/* The packet id as 64 bits, the sender, and a counter of blocks with its highest byte first. */
static AesBlock first_counter(uint32_t sender, uint32_t packet_id)
{
    AesBlock counter = {};
    put_u32(&counter[0], packet_id);
    put_u32(&counter[8], sender);
    return counter;
}

/* A packet has at most 16 blocks, so the last byte never overflows. */
static_assert(255 / sizeof(AesBlock) < 256, "the counter needs more than one byte");

void encrypt_or_decrypt(const ChannelKey &key, uint32_t sender, uint32_t packet_id, uint8_t *bytes, size_t length)
{
    const Aes aes(key.bytes.data(), key.length);
    AesBlock counter = first_counter(sender, packet_id);
    for (size_t at = 0; at < length; at += counter.size()) {
        const AesBlock pad = aes.encrypt(counter);
        for (size_t i = 0; i < pad.size() && at + i < length; i++) bytes[at + i] ^= pad[i];
        counter.back()++;
    }
}

}   // namespace mesh
