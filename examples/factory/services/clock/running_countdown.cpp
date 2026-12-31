#include "running_countdown.h"

bool RunningCountdown::start(uint32_t seconds)
{
    if (!is_length(seconds)) return false;
    length_s_ = seconds;
    ends_at_ms_ = clock_.now_ms() + seconds * 1000;
    state_ = CountdownState::Running;
    return true;
}

uint32_t RunningCountdown::left_ms() const
{
    if (state_ == CountdownState::Paused) return paused_with_ms_;
    if (state_ == CountdownState::Idle) return 0;
    const uint64_t now_ms = clock_.now_ms();
    return now_ms < ends_at_ms_ ? static_cast<uint32_t>(ends_at_ms_ - now_ms) : 0;
}

void RunningCountdown::pause()
{
    if (state_ != CountdownState::Running) return;
    paused_with_ms_ = left_ms();
    state_ = CountdownState::Paused;
}

void RunningCountdown::resume()
{
    if (state_ != CountdownState::Paused) return;
    ends_at_ms_ = clock_.now_ms() + paused_with_ms_;
    state_ = CountdownState::Running;
}

uint32_t RunningCountdown::next_wake_ms() const
{
    return state_ == CountdownState::Running ? left_ms() + 1 : 0;
}
