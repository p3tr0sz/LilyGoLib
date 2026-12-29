#include "repeat_words.h"

#include <cstddef>
#include <cstdio>

namespace alarms {

void write_repeat(uint8_t days, RepeatText &out)
{
    for (const RepeatPreset &preset : REPEAT_PRESETS) {
        if (preset.days != days) continue;
        snprintf(out, sizeof(out), "%s", preset.name);
        return;
    }
    int count = 0;
    for (const WeekDay &day : WEEK) count += (days & day.bit) != 0;
    size_t length = 0;
    out[0] = 0;
    for (const WeekDay &day : WEEK) {
        if (!(days & day.bit)) continue;
        length += snprintf(out + length, sizeof(out) - length, "%s%s", length ? " " : "",
                           count > 3 ? day.two_letters : day.three_letters);
    }
}

}   // namespace alarms
