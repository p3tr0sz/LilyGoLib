#include "timer_session.h"

#include "apps/timer/domain/presets.h"
#include "apps/timer/domain/time_left.h"

namespace timer {

static constexpr uint32_t FIRST_SUGGESTION_S = 5 * 60;

static bool is_free(const Countdown &timer) { return timer.state() == CountdownState::Idle; }

TimerSession::TimerSession(Countdowns &timers) : timers_(timers)
{
    size_t count = 0, last = 0;
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) {
        if (is_free(timers_.at(slot))) continue;
        count++;
        last = slot;
    }
    if (count == 1) look_at(last);
}

/* It counts before the length is written to the flash. When that fails the length is known until the next restart. */
bool TimerSession::start(uint32_t seconds)
{
    size_t slot = 0;
    while (slot < Countdowns::SLOTS && !is_free(timers_.at(slot))) slot++;
    if (slot == Countdowns::SLOTS || !timers_.at(slot).start(seconds)) return false;
    look_at(slot);
    if (!is_preset(seconds)) timers_.remember_length(seconds);
    return true;
}

void TimerSession::pause_or_resume(size_t slot)
{
    Countdown &timer = timers_.at(slot);
    if (timer.state() == CountdownState::Running) timer.pause();
    else timer.resume();
}

std::optional<StartedTimer> TimerSession::started(size_t slot) const
{
    const Countdown &timer = timers_.at(slot);
    if (is_free(timer)) return std::nullopt;
    const uint32_t left_ms = timer.left_ms(), length_s = timer.length_s();
    return StartedTimer{ timer.state() == CountdownState::Running, shown_seconds(left_ms), thousandths_left(left_ms, length_s),
                         length_s };
}

bool TimerSession::is_any_running() const
{
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) {
        if (timers_.at(slot).state() == CountdownState::Running) return true;
    }
    return false;
}

void TimerSession::pause_or_resume()
{
    if (looked_at_) pause_or_resume(*looked_at_);
}

void TimerSession::cancel()
{
    if (looked_at_) timers_.at(*looked_at_).cancel();
    look_away();
}

RecentLengths TimerSession::recent_lengths() const
{
    RecentLengths lengths;
    for (size_t i = 0; i < lengths.size(); i++) lengths[i] = timers_.recent_length_s(i);
    return lengths;
}

uint32_t TimerSession::suggested_length_s() const
{
    const uint32_t newest = timers_.recent_length_s(0);
    return newest ? newest : FIRST_SUGGESTION_S;
}

}   // namespace timer
