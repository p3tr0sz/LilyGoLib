#include "lap_text.h"

#include <cstdio>

namespace stopwatch {

void write_lap_time(uint64_t milliseconds, LapText &out)
{
    const uint64_t seconds = milliseconds / 1000;
    const unsigned long hours = seconds / 3600;
    const unsigned minute = seconds / 60 % 60, second = seconds % 60, hundredth = milliseconds / 10 % 100;
    if (hours) snprintf(out, sizeof(out), "%lu:%02u:%02u.%02u", hours, minute, second, hundredth);
    else snprintf(out, sizeof(out), "%02u:%02u.%02u", minute, second, hundredth);
}

}   // namespace stopwatch
