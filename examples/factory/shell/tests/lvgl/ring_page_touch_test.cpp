#if defined(LVGL_HOST_TEST)
/**
 * @file  ring_page_touch_test.cpp
 * @brief With LVGL's own events: the ring page under a finger that lies there when it opens or closes, the focus, and
 *        the memory it takes and gives back.
 */
#include "ringing_watch.h"
#include "ui_kit/tests/lvgl/swiped_page.h"

namespace {

constexpr lv_point_t LAUNCHER_ICON = { 100, 100 };

}   // namespace

TEST(ring_page_whose_time_ends_under_the_finger_taps_nothing_below)
{
    RingingWatch watch;
    watch.countdown().start(1);
    watch.run(1000 + A_MINUTE - 500);
    watch.put_finger_on("Stop");
    watch.run(1500);
    EXPECT_EQ(watch.shown(), "");
    watch.lift_finger();
    EXPECT_EQ(watch.stage.icon_taps, 0);
    watch.put_finger_on(LAUNCHER_ICON);             /* the next touch works as ever */
    watch.lift_finger();
    EXPECT_EQ(watch.stage.icon_taps, 1);
}

TEST(ring_page_that_opens_under_a_finger_is_not_answered_by_it)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.run(A_MINUTE - 250);
    watch.put_finger_on(LAUNCHER_ICON);
    watch.run(1500);
    EXPECT_TRUE(watch.shown() != "");
    watch.lift_finger();
    EXPECT_TRUE(watch.shown() != "");
    EXPECT_TRUE(watch.rings());
    EXPECT_FALSE(watch.alarms().snoozed().has_value());
}

TEST(ring_page_keeps_a_swipe_from_the_page_below)
{
    RingingWatch watch;
    SwipedPage below(watch.stage.tile);
    watch.countdown().start(1);
    watch.run(1000);
    EXPECT_TRUE(watch.shown() != "");
    watch.stage.screen.press(watch.stage.screen.finger, 5, 480);
    watch.stage.screen.slide(watch.stage.screen.finger, 150, 0, 100);
    watch.stage.screen.run(40);
    EXPECT_EQ(below.x(), 0);
    watch.lift_finger();
    EXPECT_EQ(below.times_back, 0);
    watch.tap("Stop");
    below.swipe(5, 150);
    EXPECT_EQ(below.times_back, 1);
}

TEST(ring_page_leaves_the_focus_where_it_was)
{
    RingingWatch watch;
    lv_obj_t *focused = lv_group_get_focused(lv_group_get_default());
    EXPECT_TRUE(focused != nullptr);
    watch.countdown().start(1);
    watch.run(1000);
    EXPECT_EQ(lv_group_get_focused(lv_group_get_default()), focused);
    watch.tap("Stop");
    EXPECT_EQ(lv_group_get_focused(lv_group_get_default()), focused);
}

TEST(ring_page_leaves_no_memory_and_no_timer_after_twenty_rings)
{
    RingingWatch watch;
    size_t settled = 0;
    for (int ring = 0; ring < 20; ring++) {
        watch.countdown().start(1);
        watch.run(1000);
        EXPECT_TRUE(watch.shown() != "");
        if (ring % 2) watch.tap("Stop");
        else watch.run(A_MINUTE);
        EXPECT_EQ(watch.shown(), "");
        watch.run(1000);
        if (ring == 3) settled = lvgl_blocks();
        if (ring > 3) EXPECT_EQ(lvgl_blocks(), settled);
    }
    EXPECT_EQ(s_told.notices.size(), 10u);
}

/* On the watch the first request LVGL is refused restarts the firmware. */
TEST(ring_page_closes_without_asking_for_memory)
{
    enum class End { Stop, Snooze, NobodyAnswers };
    for (const End end : { End::Stop, End::Snooze, End::NobodyAnswers }) {
        RingingWatch watch;
        watch.alarms().write(0, once(7, 1));
        watch.run(A_MINUTE_OR_SO);
        EXPECT_TRUE(watch.shown() != "");
        lv_obj_t *button = button_saying(lv_layer_top(), end == End::Snooze ? "Snooze 9 min" : "Stop");
        if (end == End::NobodyAnswers) fake_ms() += A_MINUTE;
        LvglShortage shortage;
        if (end == End::NobodyAnswers) watch.page.poll();
        else lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr);
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), 0u);
        EXPECT_EQ(watch.alarms().snoozed().has_value(), end == End::Snooze);        /* also where nothing can say so */
    }
}
#endif /* LVGL_HOST_TEST */
