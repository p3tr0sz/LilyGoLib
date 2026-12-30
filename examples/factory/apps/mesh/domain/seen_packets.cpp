#include "seen_packets.h"

#include <algorithm>

namespace mesh {

bool SeenPackets::is_new(uint32_t from, uint32_t id)
{
    const auto is_this = [&](const Seen &seen) { return seen.from == from && seen.id == id; };
    if (std::any_of(seen_.begin(), seen_.end(), is_this)) return false;
    seen_[next_] = { from, id };
    next_ = (next_ + 1) % MOST;
    return true;
}

}   // namespace mesh
