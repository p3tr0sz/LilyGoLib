#if defined(LVGL_HOST_TEST)
/**
 * @file  alarm_list_test.cpp
 * @brief The list on real LVGL: what it says of each alarm, a new one, one that rings while it is open, and the dark.
 */
#include "open_alarm.h"
#include "tools/host_test.h"
#include "ui_kit/theme.h"

using namespace alarms;

static bool is_accent(lv_obj_t *label) { return lv_color_eq(lv_obj_get_style_text_color(label, LV_PART_MAIN), UI_COLOR_ACCENT); }

TEST(alarms_that_are_none_are_said_and_can_be_added)
{
    OpenAlarm open;
    EXPECT_TRUE(open.app.list() == Words{ "No alarms" });
    EXPECT_TRUE(open.app.shows_plus());
}

TEST(alarms_are_in_the_order_of_their_slots_with_repeat_and_state)
{
    OpenAlarm open({ Alarm{ 7, 30, WEEKDAYS, true }, Alarm{ 9, 0, WEEKENDS, false }, std::nullopt, Alarm{ 6, 5, 0, true } });
    EXPECT_TRUE(open.app.list() == (Words{ "07:30 Weekdays On", "09:00 Weekends Off", "06:05 Once On" }));
    EXPECT_TRUE(open.app.shows_plus());
    EXPECT_TRUE(is_accent(find_text(open.app.row(0), "On")));
    EXPECT_FALSE(is_accent(find_text(open.app.row(1), "Off")));
}

TEST(alarms_in_all_four_slots_leave_no_button_for_a_fifth)
{
    OpenAlarm open({ Alarm{ 1, 0 }, Alarm{ 2, 0 }, Alarm{ 3, 0 } });
    EXPECT_TRUE(open.app.shows_plus());
    open.app.tap_and_wait(open.app.plus());
    open.app.pick(open.app.alarm_page(), 4, 0);
    EXPECT_EQ(open.app.list().size(), 4u);
    EXPECT_FALSE(open.app.shows_plus());
    open.app.open_row(1);
    open.app.hold(open.app.bin());
    EXPECT_TRUE(open.app.list() == (Words{ "01:00 Once On", "03:00 Once On", "04:00 Once On" }));
    EXPECT_TRUE(open.app.shows_plus());
}

TEST(alarm_that_is_new_begins_now_and_is_on_once_it_is_confirmed)
{
    OpenAlarm open;
    open.app.tap_and_wait(open.app.plus());
    lv_obj_t *const page = open.app.alarm_page();
    EXPECT_TRUE(find_text(page, "New alarm") != nullptr);
    EXPECT_EQ(open.app.wheels(page), "10:9");
    open.app.pick(page, 6, 45);
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    EXPECT_EQ(open.app.toast(), "Rings in 20 h 36 min");
    EXPECT_TRUE(open.app.list() == Words{ "06:45 Once On" });
    EXPECT_TRUE(is_same(*open.alarms.slots[0], { 6, 45, 0, true }));
}

TEST(alarm_that_is_new_and_left_is_none)
{
    OpenAlarm open;
    open.app.tap_and_wait(open.app.plus());
    open.app.back();
    EXPECT_TRUE(open.app.list() == Words{ "No alarms" });
    EXPECT_EQ(open.alarms.writes, 0);
}

TEST(alarm_that_is_new_and_not_saved_says_so_and_is_in_the_list)
{
    OpenAlarm open;
    open.alarms.can_save = false;
    open.app.tap_and_wait(open.app.plus());
    open.app.pick(open.app.alarm_page(), 6, 45);
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    EXPECT_TRUE(open.app.list() == Words{ "06:45 Once On" });
}

/* On, and it rings as soon as the watch knows the time. */
TEST(alarm_that_is_new_says_nothing_when_nobody_knows_when_it_rings)
{
    OpenAlarm open;
    open.alarms.knows_the_time = false;
    open.app.tap_and_wait(open.app.plus());
    open.app.pick(open.app.alarm_page(), 6, 45);
    EXPECT_EQ(open.app.toast(), "");
    EXPECT_TRUE(open.app.list() == Words{ "06:45 Once On" });
}

TEST(alarm_that_rings_once_is_off_in_the_open_list_and_one_with_days_stays_on)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true }, Alarm{ 7, 30, WEEKDAYS, true } });
    open.alarms.ring(0);
    open.alarms.ring(1);
    open.app.run(OpenApp::REFRESH_MS);
    EXPECT_TRUE(open.app.list() == (Words{ "07:30 Once Off", "07:30 Weekdays On" }));
    EXPECT_FALSE(is_accent(find_text(open.app.row(0), "Off")));
}

TEST(alarms_are_not_read_in_the_dark_and_right_at_once_with_the_light)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.app.power->screen_off();
    open.alarms.ring_and_snooze(0);
    open.alarms.times_read = 0;
    open.app.run(2000);
    EXPECT_EQ(open.alarms.times_read, 0);
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Once On" });
    open.app.power->screen_on();
    EXPECT_TRUE(open.app.list() == (Words{ LV_SYMBOL_BELL " 07:30 snoozed Rings again in 9 min " LV_SYMBOL_CLOSE, "07:30 Once Off" }));
    open.alarms.snooze.reset();
    open.app.run(OpenApp::REFRESH_MS);
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Once Off" });
}

static int s_drawn;
static void count_drawn(lv_event_t *) { s_drawn++; }

/* LVGL draws a label again when it is given the text that it has. */
TEST(alarms_that_stay_the_same_draw_nothing)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true }, Alarm{ 9, 0, WEEKENDS, false } });
    open.ring_and_snooze(0);
    open.app.run(500);
    s_drawn = 0;
    lv_display_add_event_cb(lv_display_get_default(), count_drawn, LV_EVENT_INVALIDATE_AREA, nullptr);
    open.alarms.snooze->left_ms -= 59000;
    open.app.run(1500);
    EXPECT_EQ(s_drawn, 0);
    open.alarms.snooze->left_ms -= 1000;
    open.app.run(OpenApp::REFRESH_MS);
    EXPECT_TRUE(s_drawn > 0);
    lv_display_remove_event_cb_with_user_data(lv_display_get_default(), count_drawn, nullptr);
}
#endif /* LVGL_HOST_TEST */
