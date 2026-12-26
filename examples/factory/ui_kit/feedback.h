/**
 * @file  feedback.h
 * @brief What a person feels when something happened. The shared widgets do not know what vibrates: the firmware says so
 *        once, when it starts.
 */
#pragma once

#include <cstdint>

enum class Feedback : uint8_t {
    Tap,        /* a control changed; use it sparingly */
    Success,    /* something asked for worked: connected, held to confirm */
    Failure,    /* it did not */
    Start,      /* something runs now: a stopwatch, a timer */
    Stop,       /* it was stopped or paused */
    Alert,      /* needs attention now */
};

/* Does nothing until there is somebody to do it. UI thread. */
void ui_feedback(Feedback kind);

/* For the start of the firmware, and for tests. nullptr: nobody. */
void ui_set_feedback(void (*give)(Feedback kind));
