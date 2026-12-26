/**
 * @file  whole_clock.h
 * @brief The parts of the clock put together, on a clock, an RTC and a store that hal/ or a test gives.
 */
#pragma once

#include "one_ring_at_a_time.h"
#include "running_stopwatch.h"

struct WholeClock {
    template <typename Store>
    WholeClock(uint32_t (*milliseconds)(), TimeOfDay &rtc, Store &store)
        : clock(milliseconds), time(rtc, clock), snooze(clock), stopwatch(clock), countdown(clock, store),
          alarms(store, time, snooze), ringing(clock, countdown, snooze, alarms),
          service{ stopwatch, countdown, alarms, ringing } {}

    LongClock clock;
    KnownTime time;
    SnoozeCountdown snooze;
    RunningStopwatch stopwatch;
    RunningCountdown countdown;
    SavedAlarms alarms;
    OneRingAtATime ringing;
    const ClockService service;
};
