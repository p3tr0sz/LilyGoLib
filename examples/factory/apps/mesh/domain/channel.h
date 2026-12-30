/**
 * @file  channel.h
 * @brief A channel: a name and a key that several people share. Whoever has both can read what is said on it.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mesh {

struct ChannelKey {
    std::array<uint8_t, 32> bytes;
    size_t length;              /* 16 or 32 */
};

struct Channel {
    const char *name;
    ChannelKey key;
};

/* The channel every new node is on. Its key is published, so it hides nothing: everybody nearby can read along. */
Channel public_channel();

/* One byte in the header of each packet, so that a receiver knows which key to try. Other channels may have the same. */
uint8_t channel_hash(const Channel &channel);

}   // namespace mesh
