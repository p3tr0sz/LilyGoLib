#include "timer_session.h"

#include "apps/timer/domain/presets.h"
#include "apps/timer/domain/time_left.h"

namespace timer {

static constexpr uint32_t FIRST_SUGGESTION_S = 5 * 60;

/* It counts before the length is written to the flash. When that fails the length is known until the next restart. */
bool TimerSession::start(uint32_t seconds)
{
    if (!countdown_.start(seconds)) return false;
    if (!is_preset(seconds)) countdown_.remember_length(seconds);
    return true;
}

void TimerSession::pause_or_resume()
{
    if (is_running()) countdown_.pause();
    else countdown_.resume();
}

uint32_t TimerSession::seconds_left() const
{
    return shown_seconds(countdown_.left_ms());
}

uint32_t TimerSession::thousandths_left() const
{
    return timer::thousandths_left(countdown_.left_ms(), countdown_.length_s());
}

RecentLengths TimerSession::recent_lengths() const
{
    RecentLengths lengths;
    for (size_t i = 0; i < lengths.size(); i++) lengths[i] = countdown_.recent_length_s(i);
    return lengths;
}

uint32_t TimerSession::suggested_length_s() const
{
    const uint32_t newest = countdown_.recent_length_s(0);
    return newest ? newest : FIRST_SUGGESTION_S;
}

}   // namespace timer
