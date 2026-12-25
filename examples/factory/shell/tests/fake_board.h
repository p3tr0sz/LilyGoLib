/**
 * @file  fake_board.h
 * @brief The board of the app list tests: it has every part that can be asked for, but the one a test
 *        takes away.
 */
#pragma once

enum class Part { None, SdStorage, ExternalI2c, Keyboard, LoraRadio, VibrationMotor, NfcReader, PulseSensor };

inline Part s_missing_part = Part::None;
