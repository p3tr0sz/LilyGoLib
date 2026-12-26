/**
 * @file  long_clock.h
 * @brief Milliseconds that do not start again at 0 after 49 days, made of the ones that do.
 *
 * Read it at least every 24 days: the shell asks what rings four times a second. Should the short clock jump back, time
 * stands still for that moment.
 */
#pragma once

#include "core/time/clock.h"
#include "core/time/elapsed_time.h"

class LongClock {
public:
    explicit LongClock(Clock short_clock) : short_clock_(short_clock) { since_last_.start(short_clock()); }
    LongClock(const LongClock &) = delete;
    LongClock &operator=(const LongClock &) = delete;

    uint64_t now_ms()
    {
        const uint32_t now = short_clock_();
        total_ += since_last_.elapsed(now);
        since_last_.start(now);
        return total_;
    }

private:
    const Clock short_clock_;
    ElapsedTime since_last_;
    uint64_t total_ = 0;
};
