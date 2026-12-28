#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  hold_press_test.cpp
 * @brief Host tests for HoldPress: a full hold, every way a press can end, a finger that moves, presses that
 *        overlap, and a UI that is slow or stands still.
 */
#include "tools/host_test.h"

#include "ui_kit/hold_press.h"

#include <initializer_list>

static const HoldLimits LIMITS = { 800, 200, 20 };      /* needed, late, reach */

/* What a touch screen reports while the finger rests on the control; counts how often the action ran. */
static int actions_while_down(HoldPress &hold, uint32_t from, uint32_t to, TouchPoint at = {})
{
    int actions = 0;
    for (uint32_t now = from; now != to; now++) {
        if (!hold.still_down(now, at)) continue;
        actions++;
        hold.acted();
    }
    return actions;
}

TEST(hold_full_hold_runs_the_action_once)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1800));
    EXPECT_EQ(1, actions_while_down(hold, 1800, 5000));
    EXPECT_FALSE(hold.release());           /* no hint after the action */
}

TEST(hold_runs_the_action_at_the_first_report_after_a_late_one)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1790));
    EXPECT_TRUE(hold.still_down(1950));
}

TEST(hold_released_early_asks_for_the_hint_and_never_fires)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1799));
    EXPECT_TRUE(hold.release());
    EXPECT_FALSE(hold.release());           /* one hint per press */
    EXPECT_EQ(0, actions_while_down(hold, 1800, 5000));
}

/* The finger was lifted before anybody saw it down for long enough, for example while the UI stood still. */
TEST(hold_released_late_without_a_report_does_not_fire)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_TRUE(hold.release());
    EXPECT_FALSE(hold.still_down(3000));
}

/* Touch reset, press lost, a scroll or swipe taking over, the control disabled. */
TEST(hold_cancelled_gives_no_hint_and_never_fires)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1300));
    hold.cancel();
    EXPECT_EQ(0, actions_while_down(hold, 1300, 5000));     /* the finger may still be down */
    EXPECT_FALSE(hold.release());
}

TEST(hold_cancelled_just_before_the_end_never_fires)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1800));
    hold.cancel();
    EXPECT_FALSE(hold.still_down(1800));
}

/* The press ended and nobody was told: there are no more reports, whatever the time. */
TEST(hold_without_reports_does_nothing_until_the_next_press)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_FALSE(hold.acting());
    hold.press(60000);
    EXPECT_EQ(0, actions_while_down(hold, 60000, 60800));
    EXPECT_TRUE(hold.still_down(60800));
}

TEST(hold_second_press_during_the_first_starts_the_time_again)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1700));
    hold.press(1750);
    EXPECT_EQ(0, actions_while_down(hold, 1750, 2550));
    EXPECT_EQ(1, actions_while_down(hold, 2550, 4000));
}

TEST(hold_works_again_after_a_cancelled_press)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    hold.cancel();
    hold.press(2000);
    EXPECT_EQ(1, actions_while_down(hold, 2000, 3000));
}

/* After a touch reset LVGL reports a finger that is still down to the control below it. */
TEST(hold_finger_that_came_down_elsewhere_never_fires)
{
    HoldPress hold(LIMITS);
    EXPECT_EQ(0, actions_while_down(hold, 0, 5000));
    EXPECT_FALSE(hold.release());
}

TEST(hold_click_is_meant_only_while_the_action_runs)
{
    HoldPress hold(LIMITS);
    EXPECT_FALSE(hold.acting());
    hold.press(0);
    EXPECT_EQ(0, actions_while_down(hold, 0, 800));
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
        HoldPress hold(LIMITS);
        hold.press(1000, { 100, 50 });
        EXPECT_EQ(0, actions_while_down(hold, 1000, 1800, point));
        EXPECT_TRUE(hold.holding());
        EXPECT_TRUE(hold.still_down(1800, point));
    }
}

TEST(hold_finger_that_moves_away_never_fires_and_gets_the_hint)
{
    const TouchPoint beyond[] = { { 121, 50 }, { 79, 50 }, { 100, 71 }, { 100, 29 }, { 115, 65 }, { 85, 35 } };
    for (TouchPoint point : beyond) {
        HoldPress hold(LIMITS);
        hold.press(1000, { 100, 50 });
        EXPECT_FALSE(hold.still_down(1100, point));
        EXPECT_FALSE(hold.holding());
        EXPECT_EQ(0, actions_while_down(hold, 1100, 2000, point));
        EXPECT_EQ(0, actions_while_down(hold, 2000, 5000, { 100, 50 }));    /* coming back is no hold */
        EXPECT_TRUE(hold.release());
        EXPECT_FALSE(hold.release());
    }
}

/* No single step is long, the finger is just slow. */
TEST(hold_slow_drag_never_fires)
{
    HoldPress hold(LIMITS);
    hold.press(1000, { 0, 0 });
    for (int32_t i = 1; i <= 80; i++) EXPECT_FALSE(hold.still_down(1000 + 10 * i, { i * 60 / 80, i * 45 / 80 }));
    EXPECT_EQ(0, actions_while_down(hold, 1800, 5000, { 60, 45 }));
}

TEST(hold_drag_that_becomes_a_scroll_gives_no_hint)
{
    HoldPress hold(LIMITS);
    hold.press(1000, { 100, 50 });
    EXPECT_FALSE(hold.still_down(1300, { 100, 90 }));
    hold.cancel();
    EXPECT_FALSE(hold.release());
}

TEST(hold_is_measured_from_where_the_latest_press_came_down)
{
    HoldPress hold(LIMITS);
    hold.press(1000, { 0, 0 });
    EXPECT_FALSE(hold.still_down(1300, { 100, 0 }));
    hold.press(2000, { 100, 0 });
    EXPECT_EQ(0, actions_while_down(hold, 2000, 2800, { 105, 0 }));
    EXPECT_TRUE(hold.still_down(2800, { 105, 0 }));
}

/* The action opens a page or disables the control, which ends the press before the action returns. */
TEST(hold_press_ending_inside_the_action_leaves_the_action_running)
{
    HoldPress hold(LIMITS);
    hold.press(0);
    EXPECT_EQ(0, actions_while_down(hold, 0, 800));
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
    HoldPress hold(LIMITS);
    hold.press(0);
    EXPECT_EQ(0, actions_while_down(hold, 0, 800));
    EXPECT_TRUE(hold.still_down(800));
    hold.press(900);
    EXPECT_FALSE(hold.acting());
    hold.acted();
    EXPECT_EQ(0, actions_while_down(hold, 900, 1700));
    EXPECT_TRUE(hold.still_down(1700));
}

TEST(hold_over_the_overflow_of_the_clock)
{
    HoldPress hold(LIMITS);
    const uint32_t before_overflow = UINT32_MAX - 299;      /* 300 ms before 0 */
    hold.press(before_overflow);
    EXPECT_EQ(0, actions_while_down(hold, before_overflow, 500));
    EXPECT_TRUE(hold.still_down(500));
}

TEST(hold_clock_that_jumps_back_is_not_a_long_hold)
{
    HoldPress hold(LIMITS);
    hold.press(5000);
    EXPECT_FALSE(hold.still_down(4999));
    EXPECT_FALSE(hold.still_down(0));
    EXPECT_EQ(0, actions_while_down(hold, 0, 800));         /* and the hold goes on from there */
    EXPECT_TRUE(hold.still_down(800));
}

TEST(hold_of_no_time_fires_at_the_first_report)
{
    HoldPress hold({ 0, 200, 20 });
    hold.press(1000);
    EXPECT_FALSE(hold.acting());
    EXPECT_TRUE(hold.still_down(1000));
}

/* ---- Gaps between two reports: the UI is slow, or stands still. ---- */

/* Down at 1000, and the next report comes after gap_ms: how much of that counts. */
static uint32_t counted_of_a_gap(uint32_t gap_ms, uint32_t next_due_ms = 0)
{
    HoldPress hold(LIMITS);
    hold.press(1000, {}, next_due_ms);
    hold.still_down(1000 + gap_ms);
    return hold.held_ms(1000 + gap_ms);
}

TEST(hold_gap_up_to_the_limit_counts_in_full)
{
    for (uint32_t gap : { 0u, 1u, 199u, 200u }) EXPECT_EQ(gap, counted_of_a_gap(gap));
}

TEST(hold_gap_beyond_the_limit_counts_as_much_as_the_limit)
{
    for (uint32_t gap : { 201u, 799u, 1200u, 60000u, 0x7FFFFFFFu }) EXPECT_EQ(200u, counted_of_a_gap(gap));
}

/* A finger that swipes over the control is there for a moment only, and the UI stands still just then. */
TEST(hold_standstill_during_a_touch_in_passing_never_fires)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_FALSE(hold.still_down(1060));
    EXPECT_FALSE(hold.still_down(2260));
    EXPECT_FALSE(hold.still_down(2280));
    EXPECT_TRUE(hold.release());            /* the hint, as for a tap */
}

TEST(hold_finger_that_is_elsewhere_after_a_standstill_is_a_drag)
{
    HoldPress hold(LIMITS);
    hold.press(1000, { 0, 0 });
    EXPECT_FALSE(hold.still_down(2200, { 60, 0 }));
    EXPECT_FALSE(hold.holding());
    EXPECT_EQ(0, actions_while_down(hold, 2200, 5000, { 60, 0 }));
}

TEST(hold_goes_on_after_a_standstill_and_needs_the_rest_of_its_time)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1301));     /* 300 ms */
    EXPECT_EQ(0, actions_while_down(hold, 2500, 2800));     /* 200 ms of the standstill and 299 more */
    EXPECT_TRUE(hold.still_down(2800));
}

/* What is missing is no more than a slow frame may take. */
TEST(hold_almost_done_before_a_standstill_fires_at_the_first_report_after_it)
{
    for (uint32_t before : { 600u, 700u, 799u }) {
        HoldPress hold(LIMITS);
        hold.press(1000);
        EXPECT_EQ(0, actions_while_down(hold, 1000, 1000 + before + 1));
        EXPECT_TRUE(hold.still_down(1000 + before + 1200));
    }
}

TEST(hold_a_little_less_done_before_a_standstill_does_not_fire_after_it)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(0, actions_while_down(hold, 1000, 1600));     /* 599 ms */
    EXPECT_FALSE(hold.still_down(2800));
    EXPECT_TRUE(hold.still_down(2801));
}

TEST(hold_with_slow_frames_takes_no_longer_than_without)
{
    for (uint32_t frame : { 1u, 16u, 50u, 100u, 160u, 200u }) {
        HoldPress hold(LIMITS);
        hold.press(1000);
        uint32_t now = 1000;
        do now += frame; while (now < 5000 && !hold.still_down(now));
        EXPECT_TRUE(now >= 1800 && now < 1800 + frame);     /* the first frame that ends after 0.8 s */
    }
}

TEST(hold_with_frames_beyond_the_limit_still_ends)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    for (uint32_t now : { 1300u, 1600u, 1900u }) EXPECT_FALSE(hold.still_down(now));
    EXPECT_TRUE(hold.still_down(2200));
}

/* The button of an encoder: LVGL reports it after 400 ms, then every 100 ms. */
TEST(hold_with_reports_far_apart_takes_as_long_as_with_many)
{
    HoldPress hold(LIMITS);
    hold.press(1000, {}, 400);
    for (uint32_t now : { 1400u, 1500u, 1600u, 1700u }) EXPECT_FALSE(hold.still_down(now, {}, 100));
    EXPECT_TRUE(hold.still_down(1800, {}, 100));
}

TEST(hold_gap_counts_up_to_the_limit_after_the_report_was_due)
{
    for (uint32_t gap : { 400u, 599u, 600u }) EXPECT_EQ(gap, counted_of_a_gap(gap, 400));
    for (uint32_t gap : { 601u, 5000u }) EXPECT_EQ(600u, counted_of_a_gap(gap, 400));
}

TEST(hold_each_report_says_anew_when_the_next_one_is_due)
{
    HoldPress hold(LIMITS);
    hold.press(1000, {}, 400);
    EXPECT_FALSE(hold.still_down(1400, {}, 100));
    EXPECT_FALSE(hold.still_down(2600, {}, 0));
    EXPECT_EQ(700u, hold.held_ms(2600));
    hold.press(3000);
    EXPECT_FALSE(hold.still_down(4000));
    EXPECT_EQ(200u, hold.held_ms(4000));
}

TEST(hold_standstill_over_the_overflow_of_the_clock_counts_like_any_other)
{
    HoldPress hold(LIMITS);
    hold.press(UINT32_MAX - 99);
    EXPECT_FALSE(hold.still_down(1100));                    /* 1200 ms later */
    EXPECT_EQ(200u, hold.held_ms(1100));
    EXPECT_EQ(0, actions_while_down(hold, 1100, 1700));
    EXPECT_TRUE(hold.still_down(1700));
}

/* What the fill of the control shows. */
TEST(hold_shows_between_two_reports_what_would_count)
{
    HoldPress hold(LIMITS);
    EXPECT_EQ(0u, hold.held_ms(1000));
    hold.press(1000);
    EXPECT_EQ(0u, hold.held_ms(1000));
    EXPECT_EQ(150u, hold.held_ms(1150));
    EXPECT_EQ(200u, hold.held_ms(9000));                    /* a look at it changes nothing */
    EXPECT_EQ(0u, hold.held_ms(999));
    EXPECT_FALSE(hold.still_down(1100));
    EXPECT_EQ(130u, hold.held_ms(1130));
}

TEST(hold_shows_the_full_time_after_the_action_and_nothing_after_a_new_press)
{
    HoldPress hold(LIMITS);
    hold.press(1000);
    EXPECT_EQ(1, actions_while_down(hold, 1000, 2000));
    EXPECT_EQ(800u, hold.held_ms(9000));
    hold.press(9500);
    EXPECT_EQ(0u, hold.held_ms(9500));
}

#endif /* LIFECYCLE_HOST_TEST */
