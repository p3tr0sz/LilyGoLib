/**
 * @file  seen_packets.h
 * @brief The packets heard last. Nodes pass on what they hear, so the same packet comes several times.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mesh {

class SeenPackets {
public:
    static constexpr size_t MOST = 64;

    /* false: it was seen before. Of more than MOST the oldest are forgotten. */
    bool is_new(uint32_t from, uint32_t id);

private:
    struct Seen {
        uint32_t from, id;          /* no packet is from 0 */
    };

    std::array<Seen, MOST> seen_ = {};
    size_t next_ = 0;
};

}   // namespace mesh
