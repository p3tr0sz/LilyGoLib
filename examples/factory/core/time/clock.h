/**
 * @file  clock.h
 * @brief Where time comes from: a function that is handed in, so that a test can put its own in its place.
 *
 * It starts again at 0 after 49 days: compare two readings with ElapsedTime (elapsed_time.h).
 */
#pragma once

#include <cstdint>

typedef uint32_t (*Clock)();            /* milliseconds, from any task */

/* The real one: since the watch started. It does not jump when the time of day is set. */
uint32_t milliseconds_since_start();
