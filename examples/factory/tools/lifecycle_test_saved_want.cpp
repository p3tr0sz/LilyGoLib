#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_saved_want.cpp
 * @brief Host tests for saved_want: boot restores the saved state (on when never saved), on takes
 *        the want and off gives it back, each change is saved once, and a want that can't start
 *        is logged and tried again by the next turn on.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

#include "../lifecycle/saved_want.h"

#include <string>

static bool s_have_saved = false;
static bool s_saved_on = true;
static std::string s_saves;

static bool fake_load(bool *on)
{
    if (!s_have_saved) return false;
    *on = s_saved_on;
    return true;
}

static void fake_save(bool on)
{
    s_have_saved = true;
    s_saved_on = on;
    s_saves += on ? "on " : "off ";
}

/* A switch whose want is a soft want on the fixture's gate (runner "R"). */
struct switch_fixture : gated_fake {
    app_resource_t want;
    const app_resource_t *wants[2];
    saved_want_t sw;

    explicit switch_fixture(bool have_saved = false, bool saved_on = true)
    {
        want = { "Wi-Fi", resource_gate_want_acquire, resource_gate_want_release, &gate };
        wants[0] = &want;
        wants[1] = nullptr;
        sw = SAVED_WANT_INIT("Wi-Fi switch", wants, fake_load, fake_save);
        s_have_saved = have_saved;
        s_saved_on = saved_on;
        s_saves.clear();
    }
};

TEST(never_saved_restores_on_and_takes_the_want)
{
    switch_fixture f;
    saved_want_restore(&f.sw);
    EXPECT_TRUE(saved_want_is_on(&f.sw));
    EXPECT_STREQ(fake_calls(), "+R");
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_STREQ(s_saves.c_str(), "");                   /* restoring saves nothing */
}

TEST(saved_off_restores_off_and_takes_nothing)
{
    switch_fixture f(true, false);
    saved_want_restore(&f.sw);
    EXPECT_FALSE(saved_want_is_on(&f.sw));
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_EQ(f.gate.wanted, 0);
}

TEST(off_saves_off_and_gives_the_want_back)
{
    switch_fixture f;
    saved_want_restore(&f.sw);
    saved_want_turn_off(&f.sw);
    EXPECT_FALSE(saved_want_is_on(&f.sw));
    EXPECT_STREQ(fake_calls(), "+R -R");                 /* nobody else wants it: it stops */
    EXPECT_STREQ(s_saves.c_str(), "off ");
    saved_want_turn_off(&f.sw);                          /* off again: nothing to save or give back */
    EXPECT_STREQ(s_saves.c_str(), "off ");
    EXPECT_STREQ(fake_calls(), "+R -R");
}

TEST(off_leaves_the_runner_to_other_wants)
{
    switch_fixture f;
    saved_want_restore(&f.sw);
    resource_gate_want(&f.gate, &f.error);               /* the web desktop's want */
    saved_want_turn_off(&f.sw);
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_STREQ(fake_calls(), "+R");
}

TEST(on_saves_on_and_takes_the_want_once)
{
    switch_fixture f(true, false);
    saved_want_restore(&f.sw);
    saved_want_turn_on(&f.sw);
    saved_want_turn_on(&f.sw);
    EXPECT_TRUE(saved_want_is_on(&f.sw));
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_STREQ(fake_calls(), "+R");
    EXPECT_STREQ(s_saves.c_str(), "on ");
}

TEST(want_waits_for_a_runner_that_does_not_start_and_goes_with_the_switch)
{
    switch_fixture f;
    f.runner.refuse = true;
    saved_want_restore(&f.sw);
    EXPECT_TRUE(saved_want_is_on(&f.sw));
    EXPECT_EQ(f.gate.wanted, 1);
    saved_want_turn_off(&f.sw);
    EXPECT_EQ(f.gate.wanted, 0);
}

TEST(a_want_that_is_refused_is_logged_and_tried_again_by_the_next_on)
{
    switch_fixture f;
    f.wants[0] = &f.runner.resource;                     /* not a want on a gate */
    f.runner.refuse = true;
    f.runner.refusal = "The Wi-Fi radio couldn't start.";
    saved_want_restore(&f.sw);
    EXPECT_TRUE(saved_want_is_on(&f.sw));                /* the user's choice stands */
    EXPECT_STREQ(test_platform_log(), "Wi-Fi switch: The Wi-Fi radio couldn't start.\n");
    f.runner.refuse = false;
    saved_want_turn_on(&f.sw);
    EXPECT_STREQ(fake_calls(), "!R +R");
    EXPECT_STREQ(s_saves.c_str(), "");                   /* it was on all along */
}

#endif /* LIFECYCLE_HOST_TEST */
