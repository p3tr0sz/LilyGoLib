#include "unasked.h"

namespace mesh {

bool Unasked::may_speak(uint32_t parts) const
{
    return settings_.presence == Presence::Announced && transmitter_.has_time_to_spare(parts);
}

/* Strangers decide how often somebody without a name writes, so only the time decides how often the watch asks. */
bool Unasked::may_ask_for_names(const Node &of) const
{
    if (asked_at_ms_ && now_() - *asked_at_ms_ < ASKS_EVERY_MS) return false;
    if (of.asked_at_ms && now_() - *of.asked_at_ms < SAME_NODE_AGAIN_MS) return false;
    return may_say_name();
}

void Unasked::asked_for_names(Node &of)
{
    asked_at_ms_ = of.asked_at_ms = now_();
}

}   // namespace mesh
