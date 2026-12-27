/**
 * @file  running_countdown.h
 * @brief The timer of the watch (clock.h).
 */
#pragma once

#include "clock_store.h"
#include "long_clock.h"

class RunningCountdown final : public Countdown {
public:
    RunningCountdown(LongClock &clock, RecentLengthStore &store) : clock_(clock), store_(store) {}

    bool start(uint32_t seconds) override;
    void pause() override;
    void resume() override;
    void cancel() override { state_ = CountdownState::Idle; }

    CountdownState state() const override { return state_; }
    uint32_t left_ms() const override;
    uint32_t length_s() const override { return length_s_; }

    uint32_t recent_length_s(size_t index) const override;
    bool remember_length(uint32_t seconds) override;

    bool take_end();                    /* true once for each end; it is idle then */
    uint32_t next_wake_ms() const;      /* as Ringing::next_wake_ms() */

private:
    LongClock &clock_;
    RecentLengthStore &store_;
    CountdownState state_ = CountdownState::Idle;
    uint32_t length_s_ = 0;
    uint64_t ends_at_ms_ = 0;           /* while running */
    uint32_t paused_with_ms_ = 0;
};
