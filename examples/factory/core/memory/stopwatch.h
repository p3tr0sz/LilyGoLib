/**
 * @file  stopwatch.h
 * @brief Milliseconds since a moment, on a 32-bit clock that wraps around after 49 days.
 *
 * The clock is read elsewhere and passed in. Should it jump back, the time so far is lost and counting starts
 * again: waiting too long does no harm here, while a jump taken for 49 days would end every wait at once.
 */
#pragma once

#include <cstdint>

class Stopwatch {
public:
    void start(uint32_t now_ms) { since_ms_ = now_ms; }

    uint32_t elapsed(uint32_t now_ms)
    {
        const uint32_t elapsed_ms = now_ms - since_ms_;
        if (elapsed_ms <= INT32_MAX) return elapsed_ms;
        since_ms_ = now_ms;
        return 0;
    }

private:
    uint32_t since_ms_ = 0;
};
