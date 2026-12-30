#include "time_words.h"

#include <algorithm>
#include <cstdio>

namespace alarms {

void write_time(uint8_t hour, uint8_t minute, TimeText &out)
{
    snprintf(out, sizeof(out), "%02u:%02u", unsigned(hour), unsigned(minute));
}

static void write_in(const char *what, uint32_t seconds, RingsInText &out)
{
    const unsigned minutes = std::max(seconds / 60 + (seconds % 60 != 0), 1u);
    const unsigned hours = minutes / 60;
    if (hours < 1) snprintf(out, sizeof(out), "%s in %u min", what, minutes);
    else if (hours < 48) snprintf(out, sizeof(out), "%s in %u h %u min", what, hours, minutes % 60);
    else if (hours % 24 == 0) snprintf(out, sizeof(out), "%s in %u days", what, hours / 24);
    else snprintf(out, sizeof(out), "%s in %u days %u h", what, hours / 24, hours % 24);
}

void write_rings_in(uint32_t seconds, RingsInText &out) { write_in("Rings", seconds, out); }
void write_rings_again_in(uint32_t seconds, RingsInText &out) { write_in("Rings again", seconds, out); }

}   // namespace alarms
