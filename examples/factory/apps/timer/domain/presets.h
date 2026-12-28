/**
 * @file  presets.h
 * @brief The lengths that are always offered.
 */
#pragma once

#include <cstdint>

namespace timer {

inline constexpr uint32_t PRESETS_S[] = { 1 * 60, 3 * 60, 5 * 60, 10 * 60, 15 * 60, 30 * 60 };

bool is_preset(uint32_t seconds);

}   // namespace timer
