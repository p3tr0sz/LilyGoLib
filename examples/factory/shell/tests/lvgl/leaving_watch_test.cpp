#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_watch_test.cpp
 * @brief With LVGL's own events: a watch on which nothing runs goes off, restarts and sleeps at once, and is as before when it
 *        could not.
 */
#include "scripted_power.h"
#include "ui_kit/tests/lvgl/swiped_page.h"

namespace {

constexpr char STILL_ON[] = " [Still on|It could not switch off. Try again.]";

}   // namespace

TEST(leaving_shows_what_comes_saves_and_goes)
{
    WatchToLeave watch;
    watch.leave(Leaving::PowerOff);
    EXPECT_EQ(watch.story(), " save 1000ms off");
    EXPECT_EQ(s_power.on_top, "Powering off...|");
    EXPECT_TRUE(s_power.picture == &picture_of_test());
    s_power.story.clear();
    watch.leave(Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
    EXPECT_EQ(s_power.on_top, "Restarting...|");
    s_power.story.clear();
    watch.leave(Leaving::Sleep);
    EXPECT_EQ(watch.story(), " save 500ms sleep");
    EXPECT_EQ(s_power.on_top, "Going to sleep...|");
    EXPECT_TRUE(s_power.picture == nullptr);            /* that of "Power off" would be a lie */
}

TEST(leaving_covers_the_page_before_anything_is_saved)
{
    WatchToLeave watch;
    lv_obj_t *on_top = nullptr;
    s_while_waiting = [&] { on_top = lv_obj_get_child(lv_layer_top(), -1); };
    watch.leave(Leaving::Sleep);
    EXPECT_TRUE(on_top != nullptr);
    EXPECT_EQ(messages_open(), 0u);             /* gone again, as the board did not sleep */
}

TEST(leaving_a_watch_that_does_not_go_off_leaves_all_as_before_and_says_so)
{
    WatchToLeave watch;
    s_power.goes_off = false;
    const uint32_t widgets = lv_obj_get_child_count(watch.page());
    watch.leave(Leaving::PowerOff);
    EXPECT_EQ(watch.story(), std::string(" save 1000ms off") + STILL_ON);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(lv_obj_get_child_count(watch.page()), widgets);
    EXPECT_TRUE(watch.is_the_encoder_here());
    int taps = 0;
    count(watch.button, LV_EVENT_CLICKED, taps);
    watch.tap(watch.button);
    EXPECT_EQ(taps, 1);
}

TEST(leaving_a_watch_that_does_not_sleep_only_shows_the_page_again)
{
    WatchToLeave watch;
    watch.leave(Leaving::Sleep);
    EXPECT_EQ(watch.story(), " save 500ms sleep");
    EXPECT_EQ(watch.shown(), "");
}

TEST(leaving_in_ship_mode_needs_usb_out_and_asks_nothing_before)
{
    WatchToLeave watch;
    const WorkInProgress recording(RunningWork::Recording);
    s_power.kind_ = PowerOffKind::ShipMode;
    s_power.is_usb_in = true;
    watch.leave(Leaving::PowerOff);
    EXPECT_EQ(watch.story(), " [Ship mode unavailable|Disconnect USB-C, then try again.]");
    EXPECT_EQ(watch.shown(), "");
}

TEST(leaving_in_ship_mode_with_usb_in_restarts_and_sleeps_all_the_same)
{
    WatchToLeave watch;
    s_power.kind_ = PowerOffKind::ShipMode;
    s_power.is_usb_in = true;
    watch.leave(Leaving::Sleep);
    watch.leave(Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 500ms sleep save 300ms restart");
}

TEST(leaving_without_memory_for_the_last_screen_goes_all_the_same)
{
    WatchToLeave watch;
    s_power.goes_off = false;
    LvglShortage shortage;
    watch.leaving.leave(Leaving::PowerOff);
    EXPECT_EQ(watch.story(), std::string(" save 1000ms off") + STILL_ON);
    EXPECT_EQ(s_power.on_top, "");
    EXPECT_EQ(shortage.refused(), 0);
}

TEST(leaving_for_the_low_battery_asks_nobody_and_takes_an_open_question_away)
{
    WatchToLeave watch;
    const WorkInProgress recording(RunningWork::Recording);
    watch.leave(Leaving::Restart);
    EXPECT_TRUE(watch.shown().find("Restart now?") != std::string::npos);
    s_power.goes_off = false;
    watch.leaving.switch_off_unasked(picture_of_test<1>());
    EXPECT_EQ(watch.story(), std::string(" save 1000ms off") + STILL_ON);
    EXPECT_EQ(s_power.on_top, "Powering off...|");
    EXPECT_TRUE(s_power.picture == &picture_of_test<1>());
    EXPECT_EQ(watch.shown(), "");
    EXPECT_TRUE(display_may_go_dark());
}

TEST(leaving_for_the_low_battery_says_that_ship_mode_needs_usb_out)
{
    WatchToLeave watch;
    s_power.kind_ = PowerOffKind::ShipMode;
    s_power.is_usb_in = true;
    watch.leaving.switch_off_unasked(picture_of_test<1>());
    EXPECT_EQ(watch.story(), " [Ship mode unavailable|Disconnect USB-C, then try again.]");
}

/* LVGL draws nothing more once the wait has begun. */
TEST(leaving_has_drawn_the_last_screen_before_anything_is_saved)
{
    WatchToLeave watch;
    static bool is_drawn;
    is_drawn = false;
    const auto drawn_cb = [](lv_event_t *) { is_drawn = texts_in(lv_layer_top()) == "Restarting...|"; };
    lv_display_add_event_cb(lv_display_get_default(), drawn_cb, LV_EVENT_REFR_READY, nullptr);
    bool was_drawn = false;
    s_while_waiting = [&] { was_drawn = is_drawn; };
    watch.leave(Leaving::Restart);
    EXPECT_TRUE(was_drawn);
    lv_display_remove_event_cb_with_user_data(lv_display_get_default(), drawn_cb, nullptr);
}

#endif /* LVGL_HOST_TEST */
