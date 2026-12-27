#include "steps_file.h"

#include <algorithm>
#include <cstdio>

namespace {

constexpr uint32_t MOST_STEPS = 9999999;            /* as many digits as are read */

bool is_sound(const DayOfSteps &day)
{
    return day.day > 0 && day.steps <= MOST_STEPS;
}

}   // namespace

std::string steps_file_text(const KeptDays &days)
{
    if (!days.today) return "{}\n";
    char text[128];
    int length = snprintf(text, sizeof(text), "{\"today\":%d,\"steps\":%u", static_cast<int>(days.today->day),
                          static_cast<unsigned>(std::min(days.today->steps, MOST_STEPS)));
    if (days.other) {
        snprintf(text + length, sizeof(text) - length, ",\"other_day\":%d,\"other_steps\":%u", static_cast<int>(days.other->day),
                 static_cast<unsigned>(std::min(days.other->steps, MOST_STEPS)));
    }
    return std::string(text) + "}\n";
}

KeptDays days_in_steps_file(const std::string &text)
{
    int day = 0, other_day = 0;
    unsigned steps = 0, other_steps = 0;
    char next = 0, end = 0;
    const int found = sscanf(text.c_str(), " { \"today\" : %6d , \"steps\" : %7u %c \"other_day\" : %6d , \"other_steps\" : %7u %c",
                             &day, &steps, &next, &other_day, &other_steps, &end);
    const bool has_one = found == 3 && next == '}';
    const bool has_two = found == 6 && next == ',' && end == '}';
    const DayOfSteps today = { day, steps }, other = { other_day, other_steps };
    if (!(has_one || has_two) || !is_sound(today)) return {};
    KeptDays days;
    days.today = today;
    if (has_two && is_sound(other) && other.day != today.day) days.other = other;
    return days;
}
