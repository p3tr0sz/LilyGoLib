/**
 * @file  packet_ids.h
 * @brief The numbers of the packets this watch sends. Other nodes drop a packet whose number they have seen, so one must not come
 *        again soon, not even after a restart.
 */
#pragma once

#include <cstdint>

namespace mesh {

class PacketIds {
public:
    /* `random`: any number, another one for each call. Never returns 0. */
    uint32_t next(uint32_t random);

private:
    uint32_t count_ = 0;
};

}   // namespace mesh
