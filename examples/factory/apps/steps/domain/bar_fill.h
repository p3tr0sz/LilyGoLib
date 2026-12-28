/**
 * @file  bar_fill.h
 * @brief How far the bar of a day is filled when all days share one scale.
 */
#pragma once

#include <cstdint>

namespace steps {

constexpr int32_t FULL_BAR = 1000;

/* The highest day fills it. LVGL's own scale would overflow with the numbers themselves. */
int32_t bar_fill(uint32_t steps, uint32_t highest);

}   // namespace steps
