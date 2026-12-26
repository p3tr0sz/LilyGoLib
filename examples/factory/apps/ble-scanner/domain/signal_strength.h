/**
 * @file  signal_strength.h
 * @brief What a received signal in dBm means for a person: one of four colours, or the length of a bar.
 */
#pragma once

#include <cstdint>

namespace ble_scanner {

enum class SignalStrength : uint8_t { Strong, Good, Weak, VeryWeak };

SignalStrength strength_of(int8_t rssi);
int32_t percent_of(int8_t rssi);        /* 0 at -95 dBm, 100 at -35 */

}   // namespace ble_scanner
