/**
 * @file  running_countdown.h
 * @brief One timer of the watch (clock.h).
 */
#pragma once

#include "clock.h"
#include "long_clock.h"

class RunningCountdown final : public Countdown {
public:
    RunningCountdown(LongClock &clock) : clock_(clock) {}       /* not explicit: several_countdowns.h fills an array */

    static bool is_length(uint32_t seconds) { return seconds > 0 && seconds <= LONGEST_S; }

    bool start(uint32_t seconds) override;
    void pause() override;
    void resume() override;
    void cancel() override { state_ = CountdownState::Idle; }

    CountdownState state() const override { return state_; }
    uint32_t left_ms() const override;
    uint32_t length_s() const override { return length_s_; }

    bool is_due() const { return state_ == CountdownState::Running && left_ms() == 0; }
    uint64_t ends_at_ms() const { return ends_at_ms_; }         /* while it runs */
    uint32_t next_wake_ms() const;                              /* as Ringing::next_wake_ms() */

private:
    LongClock &clock_;
    CountdownState state_ = CountdownState::Idle;
    uint32_t length_s_ = 0;
    uint64_t ends_at_ms_ = 0;           /* while running */
    uint32_t paused_with_ms_ = 0;
};
