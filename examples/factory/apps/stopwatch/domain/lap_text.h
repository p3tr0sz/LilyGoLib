/**
 * @file  lap_text.h
 * @brief How long a lap took, as its row says it.
 */
#pragma once

#include <cstdint>

namespace stopwatch {

typedef char LapText[24];

/* "00:12.34", and "1:00:12.34" from an hour on. */
void write_lap_time(uint64_t milliseconds, LapText &out);

}   // namespace stopwatch
