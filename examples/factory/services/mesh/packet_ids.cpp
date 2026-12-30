#include "packet_ids.h"

namespace mesh {

static constexpr uint32_t COUNTED = 0x3FF;      /* the lower bits differ for sure, the others by chance */

uint32_t PacketIds::next(uint32_t random)
{
    if (count_ == 0) count_ = random >> 16;
    count_++;
    const uint32_t id = (random & ~COUNTED) | (count_ & COUNTED);
    return id ? id : 1;
}

}   // namespace mesh
