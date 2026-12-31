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

/* Its place in the list of channels of this watch. The first one is the primary, whose name decides the frequency. */
typedef uint8_t ChannelNumber;
inline constexpr ChannelNumber PUBLIC_CHANNEL = 0;
inline constexpr size_t MOST_CHANNELS = 8;          /* as every node has them */

/* The channel every new node is on. Its key is published, so it hides nothing: everybody nearby can read along. */
Channel public_channel();
bool is_public(const Channel &channel);         /* by its key, whatever its name */

/* One byte in the header of each packet, so that a receiver knows which key to try. Other channels may have the same. */
uint8_t channel_hash(const Channel &channel);

}   // namespace mesh
