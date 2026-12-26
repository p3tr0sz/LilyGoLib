#if defined(LIFECYCLE_HOST_TEST)
#include "fake_clock_parts.h"

/* From day to day within the year: written differently from what it checks. */
LocalTime local_time_at(LocalSecond second)
{
    LocalTime time = { 1970, 1, 1, 0, 0, 0 };
    LocalSecond days = second / 86400;
    for (int length = 365; days >= length; length = is_real({ time.year, 2, 29, 0, 0, 0 }) ? 366 : 365) {
        days -= length;
        time.year++;
    }
    for (; days > 0; days--) {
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
#endif /* LIFECYCLE_HOST_TEST */
