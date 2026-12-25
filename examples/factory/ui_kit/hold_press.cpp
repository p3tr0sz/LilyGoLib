#include "hold_press.h"

bool HoldPress::within_reach(TouchPoint at) const
{
    const int32_t dx = at.x - down_at_.x, dy = at.y - down_at_.y;
    return dx * dx + dy * dy <= reach_px_ * reach_px_;
}

void HoldPress::press(uint32_t now, TouchPoint at)
{
    pressed_at_ = now;
    down_at_ = at;
    state_ = State::Holding;
}

bool HoldPress::still_down(uint32_t now, TouchPoint at)
{
    if (state_ != State::Holding) return false;
    if (!within_reach(at)) {
        state_ = State::Drifted;
        return false;
    }
    /* Signed: right over the counter's overflow, and a time before the press is not a long hold. */
    const int32_t held_ms = static_cast<int32_t>(now - pressed_at_);
    if (held_ms < static_cast<int32_t>(needed_ms_)) return false;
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
