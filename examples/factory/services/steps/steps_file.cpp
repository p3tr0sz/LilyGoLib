#include "steps_file.h"

#include <algorithm>
#include <cstdio>

namespace {

constexpr uint32_t MOST_STEPS = 9999999;            /* as many digits as are read */

/* Reads one piece of the text after the other. %n of a format is only written when all before it was there. */
class Pieces {
public:
    explicit Pieces(const std::string &text) : rest_(text.c_str()) {}

    /* `format` has %6d for the day, %7u for its steps and %n at its end. */
    bool take_day(const char *format, DayOfSteps &day)
    {
        int number = 0, length = 0;
        unsigned steps = 0;
        sscanf(rest_, format, &number, &steps, &length);
        day = { number, steps };
        return go_on(length);
    }

    bool take(const char *format)                   /* only %n */
    {
        int length = 0;
        sscanf(rest_, format, &length);
        return go_on(length);
    }

private:
    bool go_on(int length)
    {
        rest_ += length;
        return length > 0;
    }

    const char *rest_;
};

void append_if_sound(KeptDays &days, const DayOfSteps &day)
{
    if (day.day > 0 && day.steps <= MOST_STEPS) days.append(day);
}

bool take_days_before(Pieces &pieces, KeptDays &days)
{
    DayOfSteps day;
    if (pieces.take_day(" , \"other_day\" : %6d , \"other_steps\" : %7u%n", day)) {
        append_if_sound(days, day);
        return true;
    }
    if (!pieces.take(" , \"before\" : [%n")) return true;       /* there is none */
    do {
        if (!pieces.take_day(" [ %6d , %7u ]%n", day)) return false;
        append_if_sound(days, day);
    } while (pieces.take(" ,%n"));
    return pieces.take(" ]%n");
}

}   // namespace

std::string steps_file_text(const KeptDays &days)
{
    if (!days.today()) return "{}\n";
    std::string text;
    for (const DayOfSteps &day : days) {
        const bool is_today = &day == days.today(), is_first_before = &day == days.today() + 1;
        const char *const format = is_today ? "{\"today\":%d,\"steps\":%u" : is_first_before ? ",\"before\":[[%d,%u]" : ",[%d,%u]";
        char piece[48];
        snprintf(piece, sizeof(piece), format, static_cast<int>(day.day), static_cast<unsigned>(std::min(day.steps, MOST_STEPS)));
        text += piece;
    }
    const bool has_days_before = days.today() + 1 != days.end();
    return text + (has_days_before ? "]}\n" : "}\n");
}

KeptDays days_in_steps_file(const std::string &text)
{
    Pieces pieces(text);
    KeptDays days;
    DayOfSteps today;
    if (!pieces.take_day(" { \"today\" : %6d , \"steps\" : %7u%n", today)) return {};
    append_if_sound(days, today);
    if (!days.today() || !take_days_before(pieces, days) || !pieces.take(" }%n")) return {};
    return days;
}
