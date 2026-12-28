#include "hold_press.h"

#include <algorithm>

bool HoldPress::within_reach(TouchPoint at) const
{
    const int32_t dx = at.x - down_at_.x, dy = at.y - down_at_.y;
    return dx * dx + dy * dy <= limits_.reach_px * limits_.reach_px;
}

void HoldPress::press(uint32_t now, TouchPoint at, uint32_t next_due_ms)
{
    held_ms_ = 0;
    reported_at_ = now;
    next_due_ms_ = next_due_ms;
    down_at_ = at;
    state_ = State::Holding;
}

uint32_t HoldPress::held_ms(uint32_t now) const
{
    if (state_ != State::Holding) return held_ms_;
    /* Signed: right over the counter's overflow, and a time before the latest report is not a long gap. */
    const int32_t gap_ms = static_cast<int32_t>(now - reported_at_);
    if (gap_ms <= 0) return held_ms_;
    return held_ms_ + std::min(static_cast<uint32_t>(gap_ms), next_due_ms_ + limits_.late_ms);
}

bool HoldPress::still_down(uint32_t now, TouchPoint at, uint32_t next_due_ms)
{
    if (state_ != State::Holding) return false;
    if (!within_reach(at)) {
        state_ = State::Drifted;
        return false;
    }
    held_ms_ = held_ms(now);
    reported_at_ = now;
    next_due_ms_ = next_due_ms;
    if (held_ms_ < limits_.needed_ms) return false;
    state_ = State::Acting;
    return true;
}

bool HoldPress::release()
{
    const bool not_held = state_ == State::Holding || state_ == State::Drifted;
    cancel();
    return not_held;
}

void HoldPress::cancel()
{
    if (state_ != State::Acting) state_ = State::Idle;
}

void HoldPress::acted()
{
    if (state_ == State::Acting) state_ = State::Idle;
}
