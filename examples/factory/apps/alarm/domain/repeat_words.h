/**
 * @file  repeat_words.h
 * @brief The days an alarm rings on, in words. A set of days has a bit for each, bit 0 is Sunday; none: it rings once.
 */
#pragma once

#include <cstdint>

namespace alarms {

struct RepeatPreset {
    const char *name;
    uint8_t days;
};
inline constexpr RepeatPreset REPEAT_PRESETS[] = {
    { "Once", 0x00 }, { "Every day", 0x7F }, { "Weekdays", 0x3E }, { "Weekends", 0x41 },
};

struct WeekDay {
    const char *name, *three_letters, *two_letters;
    uint8_t bit;
};
/* The week begins on Monday on the watch. */
inline constexpr WeekDay WEEK[] = {
    { "Monday", "Mon", "Mo", 1 << 1 }, { "Tuesday", "Tue", "Tu", 1 << 2 }, { "Wednesday", "Wed", "We", 1 << 3 },
    { "Thursday", "Thu", "Th", 1 << 4 }, { "Friday", "Fri", "Fr", 1 << 5 }, { "Saturday", "Sat", "Sa", 1 << 6 },
    { "Sunday", "Sun", "Su", 1 << 0 },
};

typedef char RepeatText[24];

/* "Weekdays", or "Mon Wed Fri", or "Mo Tu We Th Sa" when there are more than three. */
void write_repeat(uint8_t days, RepeatText &out);

}   // namespace alarms
