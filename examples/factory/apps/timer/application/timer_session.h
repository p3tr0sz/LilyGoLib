/**
 * @file  timer_session.h
 * @brief What a person can do with the timers of the watch, and which one they look at. The timers go on without it.
 */
#pragma once

#include "services/clock/clock.h"

#include <array>
#include <optional>

namespace timer {

typedef std::array<uint32_t, Countdowns::MOST_RECENT> RecentLengths;     /* in seconds, newest first; 0: no more */

/* A timer that was started and has not rung. */
struct StartedTimer {
    bool is_running;                    /* else it is paused */
    uint32_t seconds_left;
    uint32_t thousandths_left;          /* of the length */
    uint32_t length_s;
};

class TimerSession {
public:
    /* Looks at the timer that was started already, when it is the only one. */
    explicit TimerSession(Countdowns &timers);

    /* Beside those that count, and looks at it. A length that is no preset is the newest of the recent ones then. false, and
     * nothing changes: 0, too long, or as many count as there can be. */
    bool start(uint32_t seconds);
    void pause_or_resume(size_t slot);
    std::optional<StartedTimer> started(size_t slot) const;
    bool is_any_running() const;

    /* Of the one a person looks at; without one they do nothing. */
    void look_at(size_t slot) { looked_at_ = slot; }
    void look_away() { looked_at_.reset(); }
    std::optional<StartedTimer> looked_at() const { return looked_at_ ? started(*looked_at_) : std::nullopt; }
    void pause_or_resume();
    void cancel();

    RecentLengths recent_lengths() const;
    uint32_t suggested_length_s() const;        /* for a person who picks one: the newest */

private:
    Countdowns &timers_;
    std::optional<size_t> looked_at_;           /* it may have rung since */
};

}   // namespace timer
