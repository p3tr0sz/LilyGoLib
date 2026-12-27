/**
 * @file  event_age.h
 * @brief How long ago the sensor saw something, by its own clock: 64,000 ticks a second, in 40 bits, so it starts again at 0
 *        after 198 days.
 */
#pragma once

#include <cstdint>

/* 0 also for an event that makes no sense: from after `now`, or older than the watch ever sleeps. It then counts as one of
 * this moment. */
uint32_t event_age_s(uint64_t event_ticks, uint64_t now_ticks);
