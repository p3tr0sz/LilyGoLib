/**
 * @file  motion_part.h
 * @brief The motion sensor of this board: esp/ and sim/ implement it. UI thread only.
 */
#pragma once

#include "motion.h"

struct MotionReading {
    uint32_t angle_count = 0;       /* angles measured so far, also before the sensor was last switched on */
    float roll = 0, pitch = 0, heading = 0;
    uint32_t measured_ms = 0;       /* the angles, on the clock of core/time/clock.h */
    std::optional<Acceleration> acceleration;
};

class MotionPart {
public:
    virtual bool is_ready() = 0;            /* false: there is none, or it is still being prepared */
    virtual bool switch_on() = 0;           /* false: it refused and is off */
    virtual void switch_off() = 0;
    virtual MotionReading last_reading() = 0;

protected:
    ~MotionPart() = default;
};

MotionPart &motion_part();
