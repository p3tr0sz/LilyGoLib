#include "own_name.h"

#include <algorithm>

namespace mesh {

void OwnName::put_off(uint32_t ms)
{
    put_off_at_ms_ = now_();
    put_off_ms_ = ms;
}

bool OwnName::is_due() const
{
    if (put_off_at_ms_ && now_() - *put_off_at_ms_ < put_off_ms_) return false;
    return !use_.has_said_name || is_owed_ || now_() - use_.said_name_at_ms >= SAID_EVERY_MS;
}

/* What waits is the old one. That the new one was not said is kept: the node may be closed before. */
void OwnName::changed()
{
    put_off(PUT_OFF_MS);
    waiting_.reset();
    use_.has_said_name = false;
}

void OwnName::was_asked_for()
{
    if (!use_.has_said_name || now_() - use_.said_name_at_ms >= NOT_AGAIN_MS) is_owed_ = true;
}

/* A radio that never says that it is done may have sent it all the same, so each time it waits twice as long. */
void OwnName::done(uint32_t packet, bool was_sent)
{
    if (waiting_ != packet) return;
    waiting_.reset();
    if (!was_sent) return put_off(std::clamp(put_off_ms_ * 2, PUT_OFF_MS, NOT_AGAIN_MS));
    put_off_at_ms_.reset();
    put_off_ms_ = 0;
    is_owed_ = false;
    use_.has_said_name = true;
    use_.said_name_at_ms = now_();
}

}   // namespace mesh
