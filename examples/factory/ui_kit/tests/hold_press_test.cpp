#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  hold_press_test.cpp
 * @brief Host tests for HoldPress: a full hold, every way a press can end, a finger that moves, and presses that overlap.
 */
#include "tools/host_test.h"

#include "ui_kit/hold_press.h"

static const uint32_t NEEDED_MS = 800;
static const int32_t REACH_PX = 20;

/* What a touch screen reports while the finger rests on the control; counts how often the action ran. */
static int actions_while_down(HoldPress &hold, uint32_t from, uint32_t to)
{
    int actions = 0;
    for (uint32_t now = from; now != to; now++) {
        if (!hold.still_down(now)) continue;
        actions++;
        hold.acted();
    }
    return actions;
}

TEST(hold_full_hold_runs_the_action_once)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1800));
    EXPECT_EQ(1, actions_while_down(hold, 1800, 5000));
    EXPECT_FALSE(hold.release());           /* no hint after the action */
}

TEST(hold_runs_the_action_at_the_first_report_after_a_late_one)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1790));
    EXPECT_TRUE(hold.still_down(2500));
}

TEST(hold_released_early_asks_for_the_hint_and_never_fires)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1799));
    EXPECT_TRUE(hold.release());
    EXPECT_FALSE(hold.release());           /* one hint per press */
    EXPECT_EQ(0, actions_while_down(hold, 1800, 5000));
}

/* The finger was lifted before anybody saw it down for long enough. */
TEST(hold_released_late_without_a_report_does_not_fire)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_TRUE(hold.release());
    EXPECT_FALSE(hold.still_down(3000));
}

/* Touch reset, press lost, a scroll or swipe taking over, the control disabled. */
TEST(hold_cancelled_gives_no_hint_and_never_fires)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1300));
    hold.cancel();
    EXPECT_EQ(0, actions_while_down(hold, 1300, 5000));     /* the finger may still be down */
    EXPECT_FALSE(hold.release());
}

TEST(hold_cancelled_just_before_the_end_never_fires)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1799));
    hold.cancel();
    EXPECT_FALSE(hold.still_down(1800));
}

/* The press ended and nobody was told: there are no more reports, whatever the time. */
TEST(hold_without_reports_does_nothing_until_the_next_press)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.acting());
    hold.press(60000);
    EXPECT_FALSE(hold.still_down(60799));
    EXPECT_TRUE(hold.still_down(60800));
}

TEST(hold_second_press_during_the_first_starts_the_time_again)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1700));
    hold.press(1750);
    EXPECT_EQ(0, actions_while_down(hold, 1750, 2550));
    EXPECT_EQ(1, actions_while_down(hold, 2550, 4000));
}

TEST(hold_works_again_after_a_cancelled_press)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000);
    hold.cancel();
    hold.press(2000);
    EXPECT_EQ(1, actions_while_down(hold, 2000, 3000));
}

/* After a touch reset LVGL reports a finger that is still down to the control below it. */
TEST(hold_finger_that_came_down_elsewhere_never_fires)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    EXPECT_EQ(0, actions_while_down(hold, 0, 5000));
    EXPECT_FALSE(hold.release());
}

TEST(hold_click_is_meant_only_while_the_action_runs)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    EXPECT_FALSE(hold.acting());
    hold.press(0);
    EXPECT_FALSE(hold.acting());
    EXPECT_TRUE(hold.still_down(800));
    EXPECT_TRUE(hold.acting());
    hold.acted();
    EXPECT_FALSE(hold.acting());
    EXPECT_FALSE(hold.release());
    EXPECT_FALSE(hold.acting());
}

TEST(hold_finger_that_moves_a_little_still_holds)
{
    const TouchPoint within[] = { { 120, 50 }, { 80, 50 }, { 100, 70 }, { 100, 30 }, { 114, 64 } };
    for (TouchPoint point : within) {
        HoldPress hold(NEEDED_MS, REACH_PX);
        hold.press(1000, { 100, 50 });
        EXPECT_FALSE(hold.still_down(1300, point));
        EXPECT_TRUE(hold.holding());
        EXPECT_TRUE(hold.still_down(1800, point));
    }
}

TEST(hold_finger_that_moves_away_never_fires_and_gets_the_hint)
{
    const TouchPoint beyond[] = { { 121, 50 }, { 79, 50 }, { 100, 71 }, { 100, 29 }, { 115, 65 }, { 85, 35 } };
    for (TouchPoint point : beyond) {
        HoldPress hold(NEEDED_MS, REACH_PX);
        hold.press(1000, { 100, 50 });
        EXPECT_FALSE(hold.still_down(1300, point));
        EXPECT_FALSE(hold.holding());
        EXPECT_FALSE(hold.still_down(1800, point));
        EXPECT_FALSE(hold.still_down(2000, { 100, 50 }));       /* coming back is no hold */
        EXPECT_TRUE(hold.release());
        EXPECT_FALSE(hold.release());
    }
}

/* No single step is long, the finger is just slow. */
TEST(hold_slow_drag_never_fires)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000, { 0, 0 });
    for (int32_t i = 1; i <= 80; i++) EXPECT_FALSE(hold.still_down(1000 + 10 * i, { i * 60 / 80, i * 45 / 80 }));
    EXPECT_FALSE(hold.still_down(5000, { 60, 45 }));
}

TEST(hold_drag_that_becomes_a_scroll_gives_no_hint)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000, { 100, 50 });
    EXPECT_FALSE(hold.still_down(1300, { 100, 90 }));
    hold.cancel();
    EXPECT_FALSE(hold.release());
}

TEST(hold_is_measured_from_where_the_latest_press_came_down)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(1000, { 0, 0 });
    EXPECT_FALSE(hold.still_down(1300, { 100, 0 }));
    hold.press(2000, { 100, 0 });
    EXPECT_FALSE(hold.still_down(2300, { 105, 0 }));
    EXPECT_TRUE(hold.still_down(2800, { 105, 0 }));
}

/* The action opens a page or disables the control, which ends the press before the action returns. */
TEST(hold_press_ending_inside_the_action_leaves_the_action_running)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(0);
    EXPECT_TRUE(hold.still_down(800));
    hold.cancel();
    EXPECT_TRUE(hold.acting());
    EXPECT_FALSE(hold.release());
    EXPECT_FALSE(hold.still_down(900));     /* not a second time */
    hold.acted();
    EXPECT_FALSE(hold.acting());
    EXPECT_FALSE(hold.still_down(2000));
}

TEST(hold_press_that_starts_inside_the_action_is_a_press_of_its_own)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(0);
    EXPECT_TRUE(hold.still_down(800));
    hold.press(900);
    EXPECT_FALSE(hold.acting());
    hold.acted();
    EXPECT_FALSE(hold.still_down(1699));
    EXPECT_TRUE(hold.still_down(1700));
}

TEST(hold_over_the_overflow_of_the_clock)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    const uint32_t before_overflow = UINT32_MAX - 299;      /* 300 ms before 0 */
    hold.press(before_overflow);
    EXPECT_FALSE(hold.still_down(UINT32_MAX));
    EXPECT_FALSE(hold.still_down(0));
    EXPECT_FALSE(hold.still_down(499));
    EXPECT_TRUE(hold.still_down(500));
}

TEST(hold_clock_that_jumps_back_is_not_a_long_hold)
{
    HoldPress hold(NEEDED_MS, REACH_PX);
    hold.press(5000);
    EXPECT_FALSE(hold.still_down(4999));
    EXPECT_FALSE(hold.still_down(0));
    EXPECT_TRUE(hold.still_down(5800));
}

TEST(hold_of_no_time_fires_at_the_first_report)
{
    HoldPress hold(0, REACH_PX);
    hold.press(1000);
    EXPECT_FALSE(hold.acting());
    EXPECT_TRUE(hold.still_down(1000));
}

#endif /* LIFECYCLE_HOST_TEST */
