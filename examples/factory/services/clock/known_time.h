/**
 * @file  known_time.h
 * @brief The time of day, with few readings of the RTC: they go over the bus the display and the sensors use too.
 *
 * An RTC that cannot be read, or gives a time that does not exist, is asked again every second; until it answers, time
 * goes on from its last answer.
 */
#pragma once

#include "long_clock.h"
#include "time_of_day.h"

#include <atomic>

class KnownTime {
public:
    KnownTime(TimeOfDay &rtc, LongClock &clock) : rtc_(rtc), clock_(clock) {}
    KnownTime(const KnownTime &) = delete;
    KnownTime &operator=(const KnownTime &) = delete;

    std::optional<LocalSecond> read();              /* nothing: the RTC never gave a real time */

    /* For whoever looks several times a second whether the minute is another one. Nothing also when it surely is not:
     * it has not ended, nobody set the clock, and there was no longer pause between two looks. In such a pause the
     * watch slept, and the milliseconds are not exact over a long sleep. read() in between does not count as a look. */
    std::optional<LocalSecond> read_if_minute_may_have_changed();
    void look_again_soon() { must_look_ = true; }   /* any task */

private:
    static constexpr uint32_t LONGEST_PAUSE_MS = 1000;
    static constexpr uint32_t RETRY_MS = 1000;

    bool ask_rtc();
    std::optional<LocalSecond> since_last_answer() const;

    TimeOfDay &rtc_;
    LongClock &clock_;
    std::atomic<bool> must_look_{ true };
    uint64_t last_look_ms_ = 0;
    uint64_t next_look_ms_ = 0;
    std::optional<LocalSecond> last_answer_;
    uint64_t answered_at_ms_ = 0;
};
