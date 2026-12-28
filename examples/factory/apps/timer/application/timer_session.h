/**
 * @file  timer_session.h
 * @brief What a person can do with the timer of the watch. It has no state of its own: the timer goes on without it.
 */
#pragma once

#include "services/clock/clock.h"

#include <array>

namespace timer {

typedef std::array<uint32_t, Countdown::MOST_RECENT> RecentLengths;      /* in seconds, newest first; 0: no more */

class TimerSession {
public:
    explicit TimerSession(Countdown &countdown) : countdown_(countdown) {}

    /* A length that is no preset is the newest of the recent ones then. false, and nothing changes: 0 or too long. */
    bool start(uint32_t seconds);
    void pause_or_resume();
    void cancel() { countdown_.cancel(); }

    bool is_idle() const { return countdown_.state() == CountdownState::Idle; }
    bool is_running() const { return countdown_.state() == CountdownState::Running; }
    uint32_t seconds_left() const;
    uint32_t thousandths_left() const;          /* of the length it was started with */

    RecentLengths recent_lengths() const;
    uint32_t suggested_length_s() const;        /* for a person who picks one: the newest */

private:
    Countdown &countdown_;
};

}   // namespace timer
