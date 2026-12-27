#include "running_stopwatch.h"

uint64_t RunningStopwatch::elapsed_ms() const
{
    return before_ms_ + (is_running_ ? clock_.now_ms() - started_at_ms_ : 0);
}

void RunningStopwatch::start()
{
    if (is_running_) return;
    started_at_ms_ = clock_.now_ms();
    is_running_ = true;
}

void RunningStopwatch::pause()
{
    before_ms_ = elapsed_ms();
    is_running_ = false;
}

void RunningStopwatch::reset()
{
    is_running_ = false;
    before_ms_ = 0;
    lap_count_ = 0;
}

LapResult RunningStopwatch::lap()
{
    if (!is_running_) return LapResult::NotRunning;
    if (lap_count_ == MOST_LAPS) return LapResult::Full;
    laps_ms_[lap_count_++] = elapsed_ms();
    return LapResult::Added;
}
