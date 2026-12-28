/**
 * @file  steps.h
 * @brief How many steps the watch counted today. It counts in the background, whatever the watch face shows, and also while
 *        the watch sleeps, as long as a person has it switched on.
 *
 * A step belongs to the date that the watch had when it was walked. So the count starts again at midnight, and a clock that
 * is set back or forth finds the count of the day it comes to, of the last seven days.
 *
 * UI thread only, all of it.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

struct LastDays {
    static constexpr size_t COUNT = 7;

    int32_t today;                                      /* since the beginning of 1970, by the date on the watch */
    std::array<std::optional<uint32_t>, COUNT> steps;   /* today is the last. Nothing: nobody counted on that day */
};

class StepCounter {
public:
    /* The switch in Settings. It holds at once; false: it was not saved and is lost with the next restart. Switched off
     * nothing is counted, and the number of today is kept for when it is switched on again. A board without the sensor, or
     * without a watch face to show it, is always off, and switch_on() is false. */
    virtual bool is_on() const = 0;
    virtual bool switch_on() = 0;
    virtual bool switch_off() = 0;

    /* Nothing: it is switched off, or the sensor is not ready. Reads the clock of the watch. */
    virtual std::optional<uint32_t> today() = 0;

    /* Also while it is switched off: what was counted before. Nothing: the watch has no date. Reads its clock. */
    virtual std::optional<LastDays> last_days() = 0;

    /* From the loop, in every round: it does little unless something waits. It saves the count from time to time. */
    virtual void poll() = 0;

    /* After every light sleep. The sensor does not wake the watch, and as long as its queue is not read it does not interrupt
     * again: the next poll() reads what waits, also for services/motion/ and with the counter off. Not at once, because a
     * full queue takes long and the display is to be lit first. */
    virtual void watch_was_asleep() = 0;

    /* For whoever ends the watch: poll() may be up to 9 steps or half a minute behind. Reads what waits after a sleep, which
     * can take long. false: not written, the sensor cannot be read, or there are steps that belong to no day, as the clock has had no date since they
     * were walked. Those are never in the file and end with the watch. */
    virtual bool save_now() = 0;

protected:
    ~StepCounter() = default;
};

StepCounter &step_counter();

/* Only for hw_init(), when it has read the settings. Until then nothing is counted. */
void start_step_counter(bool is_on);

#ifndef ARDUINO
/* For POST /api/_dev/parts: nobody carries the simulator around. As on the watch, a counter that is off does not see it. */
void walk_in_simulator(uint32_t steps);
#endif
