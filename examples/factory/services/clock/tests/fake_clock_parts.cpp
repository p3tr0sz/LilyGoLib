#include "fake_clock_parts.h"

/* Counted from day to day: slow, and written differently from what it checks. */
LocalTime local_time_at(LocalSecond second)
{
    LocalTime time = { 1970, 1, 1, 0, 0, 0 };
    for (LocalSecond days = second / 86400; days > 0; days--) {
        const LocalTime day = time;
        time.day++;
        if (is_real(time)) continue;
        time = { day.year, day.month + 1, 1, 0, 0, 0 };
        if (!is_real(time)) time = { day.year + 1, 1, 1, 0, 0, 0 };
    }
    time.hour = static_cast<int>(second % 86400 / 3600);
    time.minute = static_cast<int>(second % 3600 / 60);
    time.second = static_cast<int>(second % 60);
    return time;
}
