/**
 * @file  fake_motion_part.h
 * @brief A sensor whose start, refusals and samples a test decides, on a clock that the test moves. As the chip, it keeps
 *        its last values while it is off.
 */
#pragma once

#include "services/motion/shared_motion.h"

class FakeMotionPart final : public MotionPart {
public:
    bool is_ready() override { return ready; }

    bool switch_on() override
    {
        times_asked++;
        on = !refuses;
        return on;
    }

    void switch_off() override
    {
        times_off++;
        on = false;
        reading.acceleration.reset();
    }

    MotionReading last_reading() override { return reading; }

    /* The chip measures something new, at the present time. */
    void measure(float roll, float pitch, float heading)
    {
        reading.angle_count++;
        reading.roll = roll;
        reading.pitch = pitch;
        reading.heading = heading;
        reading.measured_ms = now_ms;
    }

    static uint32_t clock() { return now_ms; }
    static inline uint32_t now_ms = 0;

    bool ready = true, refuses = false, on = false;
    int times_asked = 0, times_off = 0;
    MotionReading reading;
};

/* The service on such a sensor, some time after the start of the watch. */
struct FakeMotion {
    FakeMotion() { FakeMotionPart::now_ms = 5000; }

    void wait(uint32_t ms) { FakeMotionPart::now_ms += ms; }

    FakeMotionPart part;
    SharedMotion sensor{ part, FakeMotionPart::clock };
};
