/**
 * @file  no_motor.h
 * @brief For a board that cannot vibrate.
 */
#pragma once

#include "haptic_motor.h"

class NoMotor final : public HapticMotor {
public:
    void vibrate(uint8_t) override {}
};
