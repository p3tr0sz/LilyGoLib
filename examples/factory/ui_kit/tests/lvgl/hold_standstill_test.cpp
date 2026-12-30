#if defined(LVGL_HOST_TEST)
/**
 * @file  hold_standstill_test.cpp
 * @brief hold_to_confirm() while the UI is slow or stands still, with LVGL's own events: only time in which the control
 *        was reported as held counts, and the fill shows that time.
 */
#include "tools/host_test.h"

#include "ui_kit/tests/lvgl/lvgl_memory.h"
#include "ui_kit/tests/lvgl/page_with_hold.h"

#include <initializer_list>

static const uint32_t STANDSTILL_MS = 1200;
static const uint32_t ONE_REPORT_MS = 20;                   /* LVGL reads its input every 16 ms */

/* Lets time pass in pieces of step_ms, each one frame of the UI, until the control acts. Returns how long it took. */
static uint32_t ms_until_it_acts(PageWithHold &page, uint32_t frame_ms)
{
    const uint32_t LONGEST_MS = 5000, LVGL_RUNS_MS = 5;
    uint32_t ms = 0;
    for (; actions == 0 && ms < LONGEST_MS; ms += frame_ms) {
        page.screen.stall(frame_ms - LVGL_RUNS_MS);
        page.screen.run(LVGL_RUNS_MS);
    }
    return ms;
}

/* A back swipe that has only just begun. */
TEST(control_swiped_over_during_a_standstill_does_not_act)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.slide(page.screen.finger, 8, 0, 50);
    page.screen.stall(STANDSTILL_MS);
    page.screen.run(ONE_REPORT_MS);
    EXPECT_EQ(0, actions);
    page.screen.slide(page.screen.finger, 60, 0, 150);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, confirmations);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(control_tapped_during_a_standstill_shows_only_the_hint)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.stall(STANDSTILL_MS);
    page.screen.run(60);                                    /* a tap: soon lifted */
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(1, hints);
}

TEST(control_whose_finger_was_lifted_during_a_standstill_shows_only_the_hint)
{
    PageWithHold page;
    for (ScriptedInput *input : { &page.screen.finger, &page.screen.encoder, &page.screen.keyboard }) {
        hints = 0;
        page.screen.press(*input, MIDDLE_X, MIDDLE_Y);
        page.screen.run(100);
        page.screen.stall(STANDSTILL_MS);
        page.screen.lift(*input);
        EXPECT_EQ(0, actions);
        EXPECT_EQ(1, hints);
        EXPECT_FALSE(page.fill_is_shown());
    }
}

TEST(control_held_through_a_standstill_acts_when_the_rest_of_the_time_was_seen)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(280);
    page.screen.stall(STANDSTILL_MS);                       /* counts 200 ms */
    page.screen.run(250);
    EXPECT_EQ(0, actions);
    EXPECT_TRUE(page.fill_is_shown());
    page.screen.run(100);
    EXPECT_EQ(1, actions);
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
    EXPECT_EQ(0, hints);
}

TEST(control_almost_held_long_enough_acts_right_after_a_standstill)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(700);
    page.screen.stall(STANDSTILL_MS);
    page.screen.run(ONE_REPORT_MS);
    EXPECT_EQ(1, actions);
}

TEST(control_held_while_every_frame_is_slow_takes_no_longer)
{
    for (uint32_t frame_ms : { 20u, 50u, 100u, 150u }) {
        PageWithHold page;
        page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
        const uint32_t ms = ms_until_it_acts(page, frame_ms);
        EXPECT_TRUE(ms >= 780 && ms <= 800 + frame_ms);     /* up to 20 ms were over with press() */
    }
}

/* It reports the button after 400 ms and then every 100 ms. */
TEST(control_held_with_an_encoder_takes_about_as_long_as_with_a_finger)
{
    PageWithHold page;
    page.screen.press(page.screen.encoder);
    const uint32_t ms = ms_until_it_acts(page, 10);
    EXPECT_TRUE(ms >= 780 && ms <= 900);
}

TEST(control_does_not_act_right_after_a_standstill_with_the_button_of_an_encoder_down)
{
    for (uint32_t before_ms : { 0u, 200u, 420u }) {         /* before and after LVGL's first report of it */
        PageWithHold page;
        page.screen.press(page.screen.encoder);
        page.screen.run(before_ms);
        page.screen.stall(STANDSTILL_MS);
        page.screen.run(ONE_REPORT_MS);
        EXPECT_EQ(0, actions);
        page.screen.run(300);
        EXPECT_EQ(1, actions);
        page.screen.lift(page.screen.encoder);              /* LVGL misses that when the page is gone before */
    }
}

TEST(control_does_not_act_right_after_a_standstill_with_a_key_down)
{
    PageWithHold page;
    page.screen.press(page.screen.keyboard);
    page.screen.run(400);
    page.screen.stall(STANDSTILL_MS);
    page.screen.run(ONE_REPORT_MS);
    EXPECT_EQ(0, actions);
    page.screen.run(200);
    EXPECT_EQ(1, actions);
}

/* ---- The fill ---- */

/* As wide as this time of the hold, give or take the 30 ms in which LVGL saw the press and drew the last frame. */
static bool fill_shows(const PageWithHold &page, int32_t held_ms)
{
    const int32_t wanted = CONTROL_W * held_ms / 800, frame = CONTROL_W * 30 / 800;
    return LV_ABS(page.fill_width() - wanted) <= frame;
}

TEST(fill_grows_evenly_until_the_control_acts)
{
    PageWithHold page;
    for (ScriptedInput *input : { &page.screen.finger, &page.screen.encoder, &page.screen.keyboard }) {
        page.screen.press(*input, MIDDLE_X, MIDDLE_Y);
        for (int32_t held_ms = 100; held_ms <= 700; held_ms += 100) {
            page.screen.run(held_ms == 100 ? 90 : 100);
            EXPECT_TRUE(fill_shows(page, held_ms));
        }
        page.screen.lift(*input);
    }
    EXPECT_EQ(0, actions);
}

TEST(fill_is_gone_after_the_action_while_the_finger_is_still_down)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(770);
    EXPECT_TRUE(fill_shows(page, 780));
    page.screen.run(60);
    EXPECT_EQ(1, actions);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(fill_shows_only_what_counts_of_a_standstill_and_goes_on_from_there)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(90);
    page.screen.stall(STANDSTILL_MS);
    page.screen.run(5);                                     /* perhaps before the next report */
    EXPECT_TRUE(fill_shows(page, 300));
    page.screen.run(200);
    EXPECT_TRUE(fill_shows(page, 500));
    page.screen.run(200);
    EXPECT_TRUE(fill_shows(page, 700));
    EXPECT_EQ(0, actions);
    page.screen.run(120);
    EXPECT_EQ(1, actions);
}

TEST(fill_starts_empty_after_an_earlier_hold)
{
    PageWithHold page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(1000);
    page.screen.lift(page.screen.finger);
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    EXPECT_TRUE(fill_shows(page, 10));
}

/* The simulator stood still for ever then: LVGL waits for memory for the round corners. */
TEST(fill_is_left_out_when_there_is_no_memory_for_its_round_corners_and_the_hold_counts)
{
    PageWithHold page;
    lv_obj_set_style_radius(page.control, LV_RADIUS_CIRCLE, 0);
    page.screen.run(50);
    LvglShortage shortage;
    for (const bool is_enough : { false, true }) {
        actions = 0;
        shortage.allow(is_enough ? 1024 * 1024 : 2 * CONTROL_W * CONTROL_H / 2 * 4);
        page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
        page.screen.run(300);
        EXPECT_EQ(page.fill_is_shown(), is_enough);
        page.screen.run(700);
        page.screen.lift(page.screen.finger);
        page.screen.run(50);
        EXPECT_EQ(actions, 1);
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_FALSE(lv_obj_get_style_clip_corner(page.control, LV_PART_MAIN));
    }
}

#endif /* LVGL_HOST_TEST */
