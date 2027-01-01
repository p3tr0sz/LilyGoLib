#include "packet_ids.h"

#include <algorithm>

namespace mesh {

static constexpr uint32_t COUNTED = 0x3FF;      /* the lower bits differ for sure, the others by chance */

static_assert(PacketIds::MOST < COUNTED, "there would be no free number");

uint32_t PacketIds::next(uint32_t random)
{
    if (count_ == 0) count_ = random >> 16;
    uint32_t id = 0;
    do {
        count_++;
        id = (random & ~COUNTED) | (count_ & COUNTED);
    } while (is_used(id));
    use(id);
    return id;
}

/* Places that are still empty have a 0. */
bool PacketIds::is_used(uint32_t id) const
{
    return id == 0 || std::find(used_.begin(), used_.end(), id) != used_.end();
}

void PacketIds::use(uint32_t id)
{
    used_[place_] = id;
    place_ = (place_ + 1) % MOST;
}

}   // namespace mesh
