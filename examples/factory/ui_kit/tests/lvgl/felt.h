/**
 * @file  felt.h
 * @brief What a person feels, for the tests of shared widgets.
 */
#pragma once

#include "ui_kit/feedback.h"

/* Counts what is felt while it lives. */
struct Felt {
    Felt()
    {
        taps() = 0;
        ui_set_feedback([](Feedback kind) { taps() += kind == Feedback::Tap ? 1 : 100; });
    }
    ~Felt() { ui_set_feedback(nullptr); }
    static int &taps()
    {
        static int count = 0;
        return count;
    }
};
