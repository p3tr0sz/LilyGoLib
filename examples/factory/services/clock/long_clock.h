/**
 * @file  long_clock.h
 * @brief Milliseconds that do not start again at 0 after 49 days, made of the ones that do.
 *
 * Read it at least every 24 days: the shell asks what rings four times a second. Should the short clock jump back, time
 * stands still for that moment.
 */
#pragma once

#include <cstdint>

class LongClock {
public:
    explicit LongClock(uint32_t (*short_clock)()) : short_clock_(short_clock), last_(short_clock()) {}
    LongClock(const LongClock &) = delete;
    LongClock &operator=(const LongClock &) = delete;

    uint64_t now_ms()
    {
        const uint32_t now = short_clock_();
        const uint32_t step = now - last_;
        last_ = now;
        if (step <= INT32_MAX) total_ += step;
        return total_;
    }

private:
    uint32_t (*const short_clock_)();
    uint32_t last_;
    uint64_t total_ = 0;
};
