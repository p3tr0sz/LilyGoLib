/**
 * @file  packet_ids.h
 * @brief The numbers of the packets this watch sends. Other nodes drop a packet whose number they have seen, so one must not come
 *        again soon, not even after a restart. A phone gives its packets numbers of its own.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mesh {

class PacketIds {
public:
    static constexpr size_t MOST = 64;      /* of more than that the oldest are forgotten */

    /* `random`: any number, another one for each call. Never returns 0, nor one of the last MOST. */
    uint32_t next(uint32_t random);

    /* Also 0, which no packet has. */
    bool is_used(uint32_t id) const;
    void use(uint32_t id);

private:
    std::array<uint32_t, MOST> used_ = {};
    size_t place_ = 0;
    uint32_t count_ = 0;
};

}   // namespace mesh
