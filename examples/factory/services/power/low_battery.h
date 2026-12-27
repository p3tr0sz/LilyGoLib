/**
 * @file  low_battery.h
 * @brief When a watch with an almost empty battery warns, and when it switches itself off. It only decides: the readings and
 *        the time go in, what to do comes out.
 *
 * Readings are counted and not timed, so several short looks at a watch that sleeps in between add up. While it sleeps
 * nothing is read, and the power chip has the last word.
 */
#pragma once

#include "power.h"
#include "core/time/elapsed_time.h"

struct LowBatteryTimes {
    uint32_t read_every_ms = 5000;
    uint32_t low_readings = 7;              /* one after the other: 30 s from the first to the last */
    uint32_t countdown_ms = 30 * 1000;
    uint32_t put_off_ms = 5 * 60 * 1000;
};

/* What goes on at the same time. */
enum class Meanwhile : uint8_t {
    Nothing,
    Ring,           /* an alarm or the timer: no warning begins, and one that is there waits below it */
    Writing,        /* somebody has a PowerStaysOn: the warning is shown, but waits */
};

enum class LowBatteryAdvice : uint8_t { Nothing, Warn, WarnAndWait, SwitchOff };

class LowBattery {
public:
    static constexpr uint16_t LOW_BELOW_MV = 3300;
    static constexpr uint16_t GOOD_ABOVE_MV = 3400;
    static constexpr uint16_t BELIEVED_FROM_MV = 2500;      /* no battery that still runs the watch has less */

    explicit LowBattery(const LowBatteryTimes &times = {}) : times_(times) {}

    /* Asked before each tick(). Also right before the end, so that nothing is switched off by an old reading. */
    bool wants_reading(uint32_t now_ms);
    void read(const BatteryReading &battery, uint32_t now_ms);

    /* A few times a second. The same advice comes until something changes it: whoever has switched off, or could not, calls
     * put_off(). */
    LowBatteryAdvice tick(uint32_t now_ms, Meanwhile meanwhile);
    void put_off(uint32_t now_ms);          /* "Not now" */

    uint32_t seconds_left() const { return (left_ms_ + 999) / 1000; }

private:
    enum class State : uint8_t { Watching, Warning, PutOff };

    /* So a UI thread that stood still for long does not use up a countdown that nobody could see. */
    static constexpr uint32_t LONGEST_STEP_MS = 1000;

    const LowBatteryTimes times_;
    State state_ = State::Watching;
    bool has_read_ = false;
    bool is_held_ = false;                  /* something went on at the last tick() */
    bool is_confirmed_ = false;             /* read once more after the countdown, with nothing going on */
    uint32_t low_readings_ = 0;
    uint32_t left_ms_ = 0;
    ElapsedTime since_reading_, since_tick_, since_put_off_;
};
