#include "several_countdowns.h"

uint32_t SeveralCountdowns::recent_length_s(size_t index) const
{
    const uint32_t seconds = index < MOST_RECENT ? store_.recent_length_s(index) : 0;
    return RunningCountdown::is_length(seconds) ? seconds : 0;
}

bool SeveralCountdowns::remember_length(uint32_t seconds)
{
    return RunningCountdown::is_length(seconds) && store_.add_recent_length(seconds);
}

std::optional<uint32_t> SeveralCountdowns::take_end()
{
    RunningCountdown *first = nullptr;
    for (RunningCountdown &timer : timers_) {
        if (timer.is_due() && (!first || timer.ends_at_ms() < first->ends_at_ms())) first = &timer;
    }
    if (!first) return std::nullopt;
    first->cancel();
    return first->length_s();
}

uint32_t SeveralCountdowns::next_wake_ms() const
{
    uint32_t next = 0;
    for (const RunningCountdown &timer : timers_) {
        const uint32_t wake = timer.next_wake_ms();
        if (wake && (!next || wake < next)) next = wake;
    }
    return next;
}
