/**
 * @file  time_left.h
 * @brief What of the time left is shown: whole seconds, and how much of the ring is still full.
 */
#pragma once

#include <cstdint>

namespace timer {

/* Rounded up, so that "00:00" means the end. */
uint32_t shown_seconds(uint32_t left_ms);

/* 1000: all of it is left. */
uint32_t thousandths_left(uint32_t left_ms, uint32_t length_s);

}   // namespace timer
