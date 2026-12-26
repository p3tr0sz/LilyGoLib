/**
 * @file  uptime.h
 * @brief Seconds since the start, on a 32-bit millisecond clock that wraps around after 49 days.
 *
 * On the watch that clock (millis()) also counts light sleep: ESP-IDF moves it on by the time slept when it
 * wakes up. It must be read at least once every 24 days, and should it jump back, the seconds stand still.
 */
#pragma once

#include "core/time/elapsed_time.h"

#include <cstdint>

class Uptime {
public:
    /* Every loop; the seconds until now. */
    uint32_t seconds(uint32_t now_ms)
    {
        ms_ += since_last_.elapsed(now_ms);
        since_last_.start(now_ms);
        return seconds();
    }

    /* Until the last look at the clock. */
    uint32_t seconds() const { return (uint32_t)(ms_ / 1000); }

private:
    ElapsedTime since_last_;
    uint64_t ms_ = 0;
};
