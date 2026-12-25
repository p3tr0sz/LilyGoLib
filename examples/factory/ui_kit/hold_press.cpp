#include "hold_press.h"

void HoldPress::press(uint32_t now)
{
    pressed_at_ = now;
    state_ = State::Holding;
}

bool HoldPress::still_down(uint32_t now)
{
    if (state_ != State::Holding) return false;
    /* Signed: right over the counter's overflow, and a time before the press is not a long hold. */
    const int32_t held_ms = static_cast<int32_t>(now - pressed_at_);
    if (held_ms < static_cast<int32_t>(needed_ms_)) return false;
    state_ = State::Acting;
    return true;
}

bool HoldPress::release()
{
    const bool too_early = state_ == State::Holding;
    cancel();
    return too_early;
}

void HoldPress::cancel()
{
    if (state_ == State::Holding) state_ = State::Idle;
}

void HoldPress::acted()
{
    if (state_ == State::Acting) state_ = State::Idle;
}
