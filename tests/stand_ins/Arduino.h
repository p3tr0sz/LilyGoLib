/**
 * @file  Arduino.h
 * @brief What src/sensor/Bhi260Signal.cpp needs of Arduino, for its host test: one pin and a clock.
 */
#pragma once

#include <cstdint>
#include <string>

struct StandInBoard {
    bool is_line_high = false;
    uint32_t now_ms = 1000;
    uint8_t interrupt_setting = 0x08;       /* of the sensor */
    int8_t setting_result = 0;
    std::string steps;                      /* what was done, in its order */
};
inline StandInBoard stand_in_board;

constexpr int SENSOR_INT = 8, INPUT = 1, RISING = 1;

inline int digitalRead(int) { return stand_in_board.is_line_high; }
inline uint32_t millis() { return stand_in_board.now_ms; }
inline void pinMode(int, int) { stand_in_board.steps += "pin "; }
inline void attachInterrupt(int, void (*)(), int) { stand_in_board.steps += "listen "; }
