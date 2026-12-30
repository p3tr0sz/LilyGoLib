/**
 * @file  leaving_texts.h
 * @brief What the watch says when a person switches it off, restarts it or lets it sleep: before, during, and when it could
 *        not.
 */
#pragma once

#include "services/power/power.h"

#include <string>

/* Of the last screen, and how long there is to read it. */
struct LastWords {
    const char *text;
    uint32_t shown_ms;
};
LastWords last_words(Leaving how, PowerOffKind kind);

/* Of the question whether to leave although something runs. */
struct WarningWords {
    const char *title;
    const char *leave_anyway;       /* on the button */
};
WarningWords warning_words(Leaving how, PowerOffKind kind);

/* "A recording is still running and will be cut off." There has to be something in `running`. Throws std::bad_alloc. */
std::string what_is_cut_off(WorkSet running);

/* In its place when all of that has ended while the person was thinking. */
constexpr char NOTHING_IS_CUT_OFF[] = "It has finished. Nothing will be cut off.";

/* Of a toast, when something runs and there is no memory to ask. */
const char *hold_again_text(Leaving how, PowerOffKind kind);

struct StillOnWords {
    const char *title;
    const char *text;
};
StillOnWords still_on_words(PowerOffKind kind);
