/**
 * @file  time_words.h
 * @brief The time of an alarm, and how long it is until one rings, in words.
 */
#pragma once

#include <cstdint>

namespace alarms {

typedef char TimeText[8];
typedef char RingsInText[40];

/* "07:30" */
void write_time(uint8_t hour, uint8_t minute, TimeText &out);

/* "Rings in 5 min", "Rings in 8 h 12 min". Rounded up, and never "0 min": it has not rung yet. From 48 h on "Rings in
 * 6 days 21 h" or "Rings in 2 days", without the minutes. */
void write_rings_in(uint32_t seconds, RingsInText &out);
/* "Rings again in 5 min" */
void write_rings_again_in(uint32_t seconds, RingsInText &out);

}   // namespace alarms
