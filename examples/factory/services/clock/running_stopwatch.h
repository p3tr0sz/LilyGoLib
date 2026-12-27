/**
 * @file  running_stopwatch.h
 * @brief The stopwatch of the watch (clock.h).
 */
#pragma once

#include "clock.h"
#include "long_clock.h"

#include <array>

class RunningStopwatch final : public LapStopwatch {
public:
    explicit RunningStopwatch(LongClock &clock) : clock_(clock) {}

    void start() override;
    void pause() override;
    void reset() override;
    LapResult lap() override;

    bool is_running() const override { return is_running_; }
    uint64_t elapsed_ms() const override;
    size_t lap_count() const override { return lap_count_; }
    uint64_t elapsed_at_lap_ms(size_t index) const override { return index < lap_count_ ? laps_ms_[index] : 0; }

private:
    LongClock &clock_;
    bool is_running_ = false;
    uint64_t started_at_ms_ = 0;
    uint64_t before_ms_ = 0;            /* counted before the last start */
    size_t lap_count_ = 0;
    std::array<uint64_t, MOST_LAPS> laps_ms_{};
};
