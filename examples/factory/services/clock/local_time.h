/**
 * @file  local_time.h
 * @brief The time a person reads on the watch, as numbers that can be compared and added to.
 *
 * Without time zone or summer time: a day always has 1440 minutes, and a change to summer time is a jump of the clock.
 */
#pragma once

#include <cstdint>

struct LocalTime {
    int year, month, day;       /* 2026, 1 to 12, 1 to 31 */
    int hour, minute, second;
};

/* Counted from the beginning of 1970. */
typedef int64_t LocalSecond;
typedef int32_t LocalMinute;

constexpr LocalMinute MINUTES_A_DAY = 24 * 60;

bool is_real(const LocalTime &time);                /* a date and a time that exist, from 1970 to 2099 */
LocalSecond second_of(const LocalTime &time);       /* of a real one */
int weekday_of(LocalMinute minute);                 /* 0 is Sunday */

constexpr LocalMinute minute_of(LocalSecond second)
{
    return static_cast<LocalMinute>(second / 60);
}
