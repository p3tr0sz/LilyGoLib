/**
 * @file  motion_part_sim.cpp
 * @brief A sensor that lies still at 0, 0, 0, or does what TWATCH_SIM_MOTION says:
 *
 *   TWATCH_SIM_MOTION=30,-20.5,180     roll, pitch and heading in degrees
 *   TWATCH_SIM_MOTION=missing          there is no sensor
 *   TWATCH_SIM_MOTION=silent           it is on, but nothing was measured yet
 *
 * The moving values of GET /api/sensors in the simulator are made in web_tools_hw.cpp.
 */
#ifndef ARDUINO
#include "../motion_part.h"

#include "core/time/clock.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

class SimulatedSensor final : public MotionPart {
public:
    bool is_ready() override { return !is_told("missing"); }

    bool switch_on() override
    {
        say("on");
        return true;
    }

    void switch_off() override { say("off"); }

    MotionReading last_reading() override
    {
        MotionReading reading;
        if (is_told("silent")) return reading;
        reading.angle_count = ++angle_count_;
        reading.measured_ms = milliseconds_since_start();
        reading.acceleration = Acceleration{ 0, 0, 9.81f };
        if (told_) sscanf(told_, "%f,%f,%f", &reading.roll, &reading.pitch, &reading.heading);
        return reading;
    }

private:
    /* For tests, and not in the log of the web desktop. */
    static void say(const char *what)
    {
        printf("[motion] %s\n", what);
        fflush(stdout);
    }

    bool is_told(const char *word) const { return told_ && strcmp(told_, word) == 0; }

    const char *const told_ = getenv("TWATCH_SIM_MOTION");
    uint32_t angle_count_ = 0;
};

}   // namespace

MotionPart &motion_part()
{
    static SimulatedSensor sensor;
    return sensor;
}
#endif
