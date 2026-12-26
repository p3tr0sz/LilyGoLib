/**
 * @file  haptic_motor.h
 * @brief The motor of this board: esp/ and sim/ implement it.
 */
#pragma once

#include <cstdint>

class HapticMotor {
public:
    /* Any task, as haptics.h says. Two at once play one after the other, or the later one cuts the first off. */
    virtual void vibrate(uint8_t effect) = 0;

protected:
    ~HapticMotor() = default;
};

HapticMotor &haptic_motor();
