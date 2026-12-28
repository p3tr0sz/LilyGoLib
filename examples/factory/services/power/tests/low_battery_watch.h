/**
 * @file  low_battery_watch.h
 * @brief A watch with a battery and a clock that the tests of the low battery move.
 */
#pragma once

#include "tools/host_test.h"

#include "services/power/low_battery.h"

#include <initializer_list>

inline constexpr uint32_t POLL_MS = 250, A_SECOND = 1000, A_MINUTE = 60 * A_SECOND;
inline constexpr BatteryReading LOW = { 3299, false }, BETWEEN = { 3350, false }, FULL = { 4100, false }, NO_ANSWER = { 0, false };

typedef LowBatteryAdvice Advice;

/* The shell's timer, on a watch whose battery and time the test moves. */
struct WatchOnBattery {
    explicit WatchOnBattery(uint32_t start_ms = 100000) : now_ms(start_ms) {}

    Advice poll()
    {
        if (low.wants_reading(now_ms)) {
            low.read(battery, now_ms);
            readings++;
        }
        advice = low.tick(now_ms, meanwhile);
        if (advice == Advice::SwitchOff) switched_off++;
        return advice;
    }

    Advice run(uint32_t ms)
    {
        for (uint32_t passed = 0; passed < ms; passed += POLL_MS) {
            now_ms += POLL_MS;
            poll();
        }
        return advice;
    }

    /* How long it takes until it says so; 0: not within ten minutes. */
    uint32_t ms_until(Advice wanted)
    {
        for (uint32_t passed = POLL_MS; passed <= 10 * A_MINUTE; passed += POLL_MS) {
            if (run(POLL_MS) == wanted) return passed;
        }
        return 0;
    }

    void warn()
    {
        battery = LOW;
        EXPECT_TRUE(ms_until(Advice::Warn) > 0);
    }

    /* The page shows 0 s, and the last reading is still to come. */
    void warn_and_count_down()
    {
        warn();
        for (int i = 0; low.seconds_left() > 0 && i < 1000; i++) run(POLL_MS);
        EXPECT_EQ(low.seconds_left(), 0u);
        EXPECT_EQ(switched_off, 0);
    }

    LowBattery low;
    BatteryReading battery = FULL;
    Meanwhile meanwhile = Meanwhile::Nothing;
    uint32_t now_ms;
    Advice advice = Advice::Nothing;
    int readings = 0, switched_off = 0;
};
