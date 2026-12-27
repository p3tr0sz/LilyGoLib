#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  feedback_test.cpp
 * @brief Host tests for ui_feedback(): each kind reaches whoever was set, and nobody is fine too.
 */
#include "tools/host_test.h"

#include "ui_kit/feedback.h"

#include <vector>

static std::vector<Feedback> s_felt;
static void feel(Feedback kind) { s_felt.push_back(kind); }

TEST(feedback_does_nothing_while_nobody_gives_it)
{
    ui_set_feedback(nullptr);
    ui_feedback(Feedback::Success);
}

TEST(feedback_reaches_who_gives_it_with_its_kind)
{
    s_felt.clear();
    ui_set_feedback(feel);
    ui_feedback(Feedback::Tap);
    ui_feedback(Feedback::Alert);
    ui_set_feedback(nullptr);
    ui_feedback(Feedback::Failure);
    EXPECT_TRUE((s_felt == std::vector<Feedback>{ Feedback::Tap, Feedback::Alert }));
}

#endif /* LIFECYCLE_HOST_TEST */
