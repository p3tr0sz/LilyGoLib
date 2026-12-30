/**
 * @file  power_words.h
 * @brief What the app offers and says, which depends on how the board can switch itself off.
 */
#pragma once

#include "services/power/power.h"

namespace power {

/* Where a board only sleeps when it is switched off, a second way to sleep would be the same. */
bool offers_sleep(PowerOffKind kind);

/* Of the toast after a short tap, on the other boards. */
const char *power_off_hint(PowerOffKind kind);
constexpr char SLEEP_HINT[] = "Hold to sleep";
constexpr char RESTART_HINT[] = "Hold to restart";

/* On the watch, which has only rows, and a line below them. */
const char *power_off_row(PowerOffKind kind);
const char *ship_mode_line(bool can_shut_down);
constexpr char HOLD_LINE[] = "Hold to confirm";

/* On the other boards: a card that explains, and a second line on each button. */
struct Explanation {
    const char *kind_of_end;        /* in capitals, above the title */
    const char *title;              /* on the first button too */
    const char *text;
};
Explanation explanation(PowerOffKind kind);
const char *power_off_detail(PowerOffKind kind, bool can_shut_down);
const char *sleep_detail(PowerOffKind kind);
constexpr char RESTART_DETAIL[] = "Reboot the device now";

}   // namespace power
