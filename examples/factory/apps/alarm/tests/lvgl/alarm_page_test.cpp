#if defined(LVGL_HOST_TEST)
/**
 * @file  alarm_page_test.cpp
 * @brief The page of one alarm and those over it: every control, what is said, and that the switch never says anything else
 *        than what holds.
 */
#include "open_alarm.h"
#include "tools/host_test.h"

using namespace alarms;

TEST(alarm_page_shows_the_alarm_that_was_tapped)
{
    OpenAlarm open({ Alarm{ 7, 30, WEEKDAYS, true }, std::nullopt, Alarm{ 9, 5, 0b0101010, false } });
    open.app.open_row(2);
    EXPECT_FALSE(open.app.is_switch_on());
    EXPECT_EQ(open.app.value("Time"), "09:05  " LV_SYMBOL_RIGHT);
    EXPECT_EQ(open.app.value("Repeat"), "Mon Wed Fri  " LV_SYMBOL_RIGHT);
    open.app.back();
    open.app.open_row(0);
    EXPECT_TRUE(open.app.is_switch_on());
    EXPECT_EQ(open.app.value("Time"), "07:30  " LV_SYMBOL_RIGHT);
}

TEST(alarm_switch_saves_at_once_and_says_when_it_rings)
{
    OpenAlarm open({ Alarm{ 7, 30, WEEKDAYS, false } });
    open.app.open_row(0);
    open.app.tap_switch();
    EXPECT_TRUE(open.app.is_switch_on());
    EXPECT_TRUE(is_same(*open.alarms.slots[0], { 7, 30, WEEKDAYS, true }));
    EXPECT_EQ(open.app.toast(), "Rings in 69 h 21 min");
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Weekdays On" });
    open.app.run(OpenApp::TOAST_MS);
    open.app.tap_switch();
    EXPECT_FALSE(open.app.is_switch_on());
    EXPECT_FALSE(open.alarms.slots[0]->is_on);
    EXPECT_EQ(open.app.toast(), "");
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Weekdays Off" });
}

TEST(alarm_time_begins_at_the_one_it_has_and_switches_it_on_for_all_to_see)
{
    OpenAlarm open({ Alarm{ 9, 5, WEEKENDS, false } });
    open.app.open_row(0);
    open.app.tap_and_wait(open.app.row_with(open.app.alarm_page(), "Time"));
    EXPECT_TRUE(find_text(open.app.second_page(), "Alarm time") != nullptr);
    EXPECT_EQ(open.app.wheels(open.app.second_page()), "9:5");
    open.app.pick(open.app.second_page(), 23, 59);
    EXPECT_TRUE(open.app.second_page() == nullptr);
    EXPECT_TRUE(open.app.is_switch_on());
    EXPECT_EQ(open.app.value("Time"), "23:59  " LV_SYMBOL_RIGHT);
    EXPECT_EQ(open.app.toast(), "Rings in 37 h 50 min");
    EXPECT_TRUE(is_same(*open.alarms.slots[0], { 23, 59, WEEKENDS, true }));
    EXPECT_TRUE(open.app.list() == Words{ "23:59 Weekends On" });
}

TEST(alarm_time_that_is_left_changes_nothing)
{
    OpenAlarm open({ Alarm{ 9, 5, WEEKENDS, false } });
    open.app.open_row(0);
    open.app.tap_and_wait(open.app.row_with(open.app.alarm_page(), "Time"));
    lv_roller_set_selected(open.app.wheel(open.app.second_page(), 0), 3, LV_ANIM_OFF);
    open.app.back();
    EXPECT_FALSE(open.app.is_switch_on());
    EXPECT_EQ(open.app.value("Time"), "09:05  " LV_SYMBOL_RIGHT);
    EXPECT_EQ(open.alarms.writes, 0);
}

static uint8_t days_shown(OpenApp &app)
{
    static const char *const DAYS[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    uint8_t days = 0;
    for (int day = 0; day < 7; day++) {
        lv_obj_t *const control = ui_row_control(app.row_with(app.second_page(), DAYS[day]));
        if (lv_obj_has_state(control, LV_STATE_CHECKED)) days |= static_cast<uint8_t>(1 << day);
    }
    return days;
}

/* The preset with the check mark; "" without one. */
static std::string preset_shown(OpenApp &app)
{
    std::string found;
    for (const char *name : { "Once", "Every day", "Weekdays", "Weekends" }) {
        if (whole_text(ui_row_control(app.row_with(app.second_page(), name))) == LV_SYMBOL_OK) found += name;
    }
    return found;
}

TEST(alarm_repeat_takes_a_preset_and_shows_its_days)
{
    static const struct { const char *name; uint8_t days; const char *said; } PRESETS[] = {
        { "Weekdays", WEEKDAYS, "Rings in 69 h 21 min" }, { "Every day", 0x7F, "Rings in 21 h 21 min" },
        { "Weekdays", WEEKDAYS, "Rings in 69 h 21 min" }, { "Weekends", WEEKENDS, "Rings in 21 h 21 min" },
        { "Once", 0, "Rings in 21 h 21 min" },
    };
    OpenAlarm open({ Alarm{ 7, 30, 0b0101010, true } });
    open.app.open_row(0);
    open.app.open_repeat();
    EXPECT_EQ(preset_shown(open.app), "");
    EXPECT_EQ(int(days_shown(open.app)), 0b0101010);
    for (const auto &preset : PRESETS) {
        open.app.tap(open.app.row_with(open.app.second_page(), preset.name));
        EXPECT_EQ(int(open.alarms.slots[0]->days), int(preset.days));
        EXPECT_EQ(int(days_shown(open.app)), int(preset.days));
        EXPECT_EQ(preset_shown(open.app), preset.name);
        EXPECT_EQ(open.app.toast(), preset.said);
        open.app.run(OpenApp::TOAST_MS);
    }
}

TEST(alarm_repeat_takes_each_day_by_itself_and_finds_the_preset)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.app.open_row(0);
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Sunday"));
    EXPECT_EQ(int(open.alarms.slots[0]->days), 1);
    EXPECT_EQ(preset_shown(open.app), "");
    open.app.tap(open.app.row_with(open.app.second_page(), "Saturday"));
    EXPECT_EQ(int(open.alarms.slots[0]->days), int(WEEKENDS));
    EXPECT_EQ(preset_shown(open.app), "Weekends");
    open.app.tap(open.app.row_with(open.app.second_page(), "Sunday"));
    open.app.tap(open.app.row_with(open.app.second_page(), "Saturday"));
    EXPECT_EQ(int(open.alarms.slots[0]->days), 0);
    EXPECT_EQ(preset_shown(open.app), "Once");
}

TEST(alarm_that_rang_once_comes_on_with_its_first_day_and_stays_on_with_the_next)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, false } });
    open.app.open_row(0);
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Friday"));
    EXPECT_EQ(open.app.toast(), "Rings in 165 h 21 min");
    open.app.tap(open.app.row_with(open.app.second_page(), "Monday"));
    EXPECT_EQ(open.app.toast(), "Rings in 69 h 21 min");
    open.app.back();
    EXPECT_TRUE(open.app.is_switch_on());
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Mon Fri On" });
}

/* Each tap while the message before it is still there. */
TEST(alarm_days_changed_quickly_leave_only_the_message_of_the_last_change)
{
    static const struct { const char *day, *said; } TAPS[] = {
        { "Friday", "Rings in 165 h 21 min" }, { "Monday", "Rings in 69 h 21 min" }, { "Saturday", "Rings in 21 h 21 min" },
        { "Saturday", "Rings in 69 h 21 min" }, { "Monday", "Rings in 165 h 21 min" }, { "Friday", "Rings in 21 h 21 min" },
    };
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.app.open_row(0);
    open.app.open_repeat();
    for (const auto &tap : TAPS) {
        open.app.tap(open.app.row_with(open.app.second_page(), tap.day));
        EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), 1u);
        EXPECT_EQ(open.app.toast(), tap.said);
    }
    EXPECT_EQ(int(open.alarms.slots[0]->days), 0);
    EXPECT_TRUE(open.alarms.slots[0]->is_on);
    open.app.run(OpenApp::TOAST_MS);
    EXPECT_EQ(open.app.toast(), "");
}

TEST(alarm_days_say_nothing_while_the_watch_does_not_know_the_time)
{
    OpenAlarm open({ Alarm{ 7, 30, WEEKENDS, true } });
    open.alarms.knows_the_time = false;
    open.app.open_row(0);
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Weekdays"));
    EXPECT_EQ(int(open.alarms.slots[0]->days), int(WEEKDAYS));
    EXPECT_EQ(open.app.toast(), "");
}

TEST(alarm_repeat_shows_on_the_page_and_in_the_list_and_leaves_the_switch)
{
    OpenAlarm open({ Alarm{ 7, 30, 0b0000010, false } });
    open.app.open_row(0);
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Friday"));
    EXPECT_EQ(open.app.toast(), "");
    open.app.back();
    EXPECT_EQ(open.app.value("Repeat"), "Mon Fri  " LV_SYMBOL_RIGHT);
    EXPECT_FALSE(open.app.is_switch_on());
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Mon Fri Off" });
}

TEST(alarm_bin_needs_a_hold)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true }, Alarm{ 9, 0, 0, true } });
    open.app.open_row(0);
    open.app.tap(open.app.bin());
    EXPECT_EQ(open.app.toast(), "Hold to confirm");
    EXPECT_TRUE(open.alarms.slots[0].has_value());
    open.app.run(OpenApp::TOAST_MS);
    open.app.hold(open.app.bin());
    EXPECT_EQ(open.app.toast(), "Alarm deleted");
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    EXPECT_TRUE(open.app.list() == Words{ "09:00 Once On" });
    EXPECT_FALSE(open.alarms.slots[0].has_value());
}

TEST(alarm_change_that_is_not_saved_is_said_and_shown_as_it_holds)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, false } });
    open.alarms.can_save = false;
    open.app.open_row(0);
    open.app.tap_switch();
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    EXPECT_TRUE(open.app.is_switch_on());
    open.app.run(OpenApp::TOAST_MS);
    open.app.pick_time(8, 0);
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    EXPECT_EQ(open.app.value("Time"), "08:00  " LV_SYMBOL_RIGHT);
    open.app.run(OpenApp::TOAST_MS);
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Weekdays"));
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    open.app.run(OpenApp::TOAST_MS);
    open.app.back();
    EXPECT_TRUE(open.app.list() == Words{ "08:00 Weekdays On" });
    open.app.hold(open.app.bin());
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    EXPECT_TRUE(open.app.list() == Words{ "No alarms" });
}

/* It cannot happen today: only this app deletes one. */
TEST(alarm_that_is_gone_does_not_come_on)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, false } });
    open.app.open_row(0);
    open.alarms.slots[0].reset();
    open.app.tap_switch();
    EXPECT_EQ(open.app.toast(), "The change was not saved");
    EXPECT_FALSE(open.alarms.slots[0].has_value());
}

TEST(alarm_that_rings_once_is_off_on_its_open_page_and_on_those_below)
{
    for (const bool is_on_repeat : { false, true }) {
        OpenAlarm open({ Alarm{ 7, 30, 0, true } });
        open.app.open_row(0);
        if (is_on_repeat) open.app.open_repeat();
        open.alarms.ring(0);
        open.app.run(OpenApp::REFRESH_MS);
        EXPECT_FALSE(open.app.is_switch_on());
        EXPECT_TRUE(open.app.list() == Words{ "07:30 Once Off" });
        if (is_on_repeat) open.app.back();
        open.app.tap_switch();
        EXPECT_TRUE(open.alarms.slots[0]->is_on);
        EXPECT_TRUE(open.app.is_switch_on());
    }
}

TEST(alarm_that_rang_in_the_dark_is_off_on_its_page_with_the_light)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.app.open_row(0);
    open.app.power->screen_off();
    open.alarms.ring(0);
    open.app.run(1000);
    EXPECT_TRUE(open.app.is_switch_on());
    open.app.power->screen_on();
    EXPECT_FALSE(open.app.is_switch_on());
}
#endif /* LVGL_HOST_TEST */
