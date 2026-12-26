/**
 * @file  haptic_motor_sim.cpp
 * @brief The simulator says on its output what the watch would play, for people and for tests.
 */
#ifndef ARDUINO

#include "../haptic_motor.h"

#include <stdio.h>

namespace {

/* Not in the log of the web desktop: every tap would push a line out of it. */
class PrintedMotor final : public HapticMotor {
public:
    void vibrate(uint8_t effect) override
    {
        printf("[haptics] effect %u\n", effect);
        fflush(stdout);
    }
};

}   // namespace

HapticMotor &haptic_motor()
{
    static PrintedMotor motor;
    return motor;
}

#endif /* !ARDUINO */
