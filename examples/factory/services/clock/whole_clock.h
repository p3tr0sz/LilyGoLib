/**
 * @file  whole_clock.h
 * @brief The parts of the clock put together, on a clock, an RTC and a store that hal/ or a test gives.
 */
#pragma once

#include "one_ring_at_a_time.h"
#include "running_stopwatch.h"

struct WholeClock {
    template <typename Store>
    WholeClock(Clock milliseconds, TimeOfDay &rtc, Store &store)
        : clock(milliseconds), time(rtc, clock), snooze(clock), stopwatch(clock), countdowns(clock, store),
          alarms(store, time, clock, snooze), ringing(clock, countdowns, snooze, alarms),
          service{ stopwatch, countdowns, alarms, ringing } {}

    LongClock clock;
    KnownTime time;
    SnoozeCountdown snooze;
    RunningStopwatch stopwatch;
    SeveralCountdowns countdowns;
    SavedAlarms alarms;
    OneRingAtATime ringing;
    const ClockService service;
};
