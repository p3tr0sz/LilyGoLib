#include "channel.h"

namespace mesh {

/* docs/mesh-roadmap.md, "Protocol reference". An unnamed channel goes by the name of its modem preset. */
static constexpr Channel PUBLIC = {
    "LongFast",
    { { 0xD4, 0xF1, 0xBB, 0x3A, 0x20, 0x29, 0x07, 0x59, 0xF0, 0xBC, 0xFF, 0xAB, 0xCF, 0x4E, 0x69, 0x01 }, 16 },
};

Channel public_channel()
{
    return PUBLIC;
}

bool is_public(const Channel &channel)
{
    return channel.key.length == PUBLIC.key.length && channel.key.bytes == PUBLIC.key.bytes;
}

uint8_t channel_hash(const Channel &channel)
{
    uint8_t hash = 0;
    for (const char *letter = channel.name; *letter; letter++) hash ^= static_cast<uint8_t>(*letter);
    for (size_t i = 0; i < channel.key.length; i++) hash ^= channel.key.bytes[i];
    return hash;
}

}   // namespace mesh
