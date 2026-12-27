/**
 * @file  snooze_countdown.h
 * @brief The one snooze of the watch (clock.h).
 */
#pragma once

#include "clock.h"
#include "long_clock.h"

/* An alarm that rings, or rang: which slot, and the time it was set to then. */
struct RungAlarm {
    size_t slot;
    uint8_t hour, minute;
};

class SnoozeCountdown {
public:
    explicit SnoozeCountdown(LongClock &clock) : clock_(clock) {}

    void start(const RungAlarm &alarm);     /* in place of one that runs */
    void cancel() { alarm_.reset(); }
    std::optional<Snooze> running() const;

    std::optional<RungAlarm> take_due();    /* the snooze is over then */
    uint32_t next_wake_ms() const;          /* as Ringing::next_wake_ms() */

private:
    uint32_t left_ms() const;

    LongClock &clock_;
    std::optional<RungAlarm> alarm_;
    uint64_t due_at_ms_ = 0;
};
