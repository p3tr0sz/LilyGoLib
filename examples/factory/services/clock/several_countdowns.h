/**
 * @file  several_countdowns.h
 * @brief All timers of the watch and the lengths a person chose for them (clock.h).
 */
#pragma once

#include "clock_store.h"
#include "running_countdown.h"

#include <array>

class SeveralCountdowns final : public Countdowns {
public:
    SeveralCountdowns(LongClock &clock, RecentLengthStore &store)
        : store_(store), timers_{ { { clock }, { clock }, { clock }, { clock }, { clock } } } {}

    Countdown &at(size_t slot) override { return timers_[slot]; }
    const Countdown &at(size_t slot) const override { return timers_[slot]; }

    uint32_t recent_length_s(size_t index) const override;
    bool remember_length(uint32_t seconds) override;

    /* The length of the timer that ended first of those that nobody took yet. It is idle then. */
    std::optional<uint32_t> take_end();
    uint32_t next_wake_ms() const;              /* as Ringing::next_wake_ms() */

private:
    RecentLengthStore &store_;
    std::array<RunningCountdown, SLOTS> timers_;
};
