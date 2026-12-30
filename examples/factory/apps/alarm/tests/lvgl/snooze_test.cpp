#if defined(LVGL_HOST_TEST)
/**
 * @file  snooze_test.cpp
 * @brief The alarm that is snoozed: how it is shown, which finger ends it, and that nobody loses it unnoticed on any way
 *        through its page.
 */
#include "open_alarm.h"
#include "tools/host_test.h"

using namespace alarms;

static const std::string PILL = LV_SYMBOL_BELL " 07:30 snoozed Rings again in 9 min " LV_SYMBOL_CLOSE;
static const std::string CANCELLED = "Snooze cancelled";

/* "07:30" has rung, is snoozed and, as it rings once, off; its page is open. */
struct SnoozedOnItsPage : OpenAlarm {
    explicit SnoozedOnItsPage(const Alarm &alarm = { 7, 30, 0, true }) : OpenAlarm({ Alarm{ 9, 0, WEEKENDS, false }, alarm })
    {
        ring_and_snooze(1);
        app.open_row(1);
    }
    bool is_snoozed() { return alarms.snooze.has_value() && app.list()[0] == PILL; }
    bool is_over() { return !alarms.snooze && lv_obj_has_flag(app.snooze_pill(), LV_OBJ_FLAG_HIDDEN); }
};

TEST(snooze_is_shown_above_the_alarms_with_its_time_and_goes_when_it_rings)
{
    OpenAlarm open({ Alarm{ 9, 0, WEEKENDS, false }, Alarm{ 7, 30, 0, true } });
    EXPECT_TRUE(open.app.list() == (Words{ "09:00 Weekends Off", "07:30 Once On" }));
    open.ring_and_snooze(1);
    EXPECT_TRUE(open.app.list() == (Words{ PILL, "09:00 Weekends Off", "07:30 Once Off" }));
    open.alarms.snooze.reset();
    open.app.run(OpenApp::REFRESH_MS);
    EXPECT_TRUE(open.app.list() == (Words{ "09:00 Weekends Off", "07:30 Once Off" }));
}

TEST(snooze_that_is_there_when_the_app_opens_is_shown_at_once)
{
    FakeAlarms alarms = OpenAlarm::with({ Alarm{ 7, 30, 0, true } });
    alarms.ring_and_snooze(0);
    OpenApp app(alarms);
    EXPECT_EQ(app.list()[0], PILL);
}

TEST(snooze_counts_whole_minutes_down_to_one)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.ring_and_snooze(0);
    static const struct { uint32_t left_ms; const char *words; } CASES[] = {
        { 540000, "Rings again in 9 min" }, { 480001, "Rings again in 9 min" }, { 480000, "Rings again in 8 min" },
        { 60001, "Rings again in 2 min" }, { 60000, "Rings again in 1 min" }, { 1, "Rings again in 1 min" }, { 0, "Rings again in 1 min" },
    };
    for (const auto &one : CASES) {
        open.alarms.snooze->left_ms = one.left_ms;
        open.app.run(OpenApp::REFRESH_MS);
        EXPECT_TRUE(find_text(open.app.snooze_pill(), one.words) != nullptr);
    }
}

TEST(snooze_of_a_later_alarm_takes_the_place_of_the_first)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true }, Alarm{ 7, 35, WEEKDAYS, true } });
    open.ring_and_snooze(0);
    open.alarms.snooze->left_ms = 60000;
    open.app.run(OpenApp::REFRESH_MS);
    open.ring_and_snooze(1);
    EXPECT_TRUE(open.app.list() == (Words{ LV_SYMBOL_BELL " 07:35 snoozed Rings again in 9 min " LV_SYMBOL_CLOSE, "07:30 Once Off",
                                           "07:35 Weekdays On" }));
}

TEST(snooze_ends_with_a_tap_on_its_button_and_is_said)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.ring_and_snooze(0);
    open.app.tap(open.app.cancel_button());
    EXPECT_FALSE(open.alarms.snooze.has_value());
    EXPECT_EQ(open.app.toast(), CANCELLED);
    EXPECT_TRUE(open.app.list() == Words{ "07:30 Once Off" });
}

/* The ring page lies over it at that moment, but a finger may be faster. */
TEST(snooze_that_rings_already_is_not_said_to_be_cancelled)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.ring_and_snooze(0);
    open.alarms.snooze.reset();
    open.app.tap(open.app.cancel_button());
    EXPECT_EQ(open.app.toast(), "");
}

TEST(snooze_goes_on_after_a_tap_or_a_hold_beside_its_button)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true } });
    open.ring_and_snooze(0);
    open.app.tap(open.app.snooze_pill());
    open.app.hold(open.app.snooze_pill());
    open.app.tap(find_text(open.app.snooze_pill(), LV_SYMBOL_BELL));
    open.app.tap(find_text(open.app.snooze_pill(), "07:30 snoozed"));
    EXPECT_TRUE(open.alarms.snooze.has_value());
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    EXPECT_EQ(open.app.toast(), "");
}

TEST(snooze_goes_on_when_a_finger_on_its_button_scrolls_the_list)
{
    OpenAlarm open({ Alarm{ 7, 30, 0, true }, Alarm{ 8, 0 }, Alarm{ 8, 30 }, Alarm{ 9, 0 } });
    open.ring_and_snooze(0);
    ScriptedScreen &screen = ScriptedScreen::get();
    open.app.press(open.app.cancel_button());
    screen.slide(screen.finger, 0, -80, 200);
    screen.lift(screen.finger);
    open.app.run(500);
    EXPECT_TRUE(lv_obj_get_scroll_y(open.app.page()) > 0);
    EXPECT_TRUE(open.alarms.snooze.has_value());
}

TEST(snooze_goes_on_when_its_alarm_is_switched_on_again)
{
    SnoozedOnItsPage open;
    EXPECT_FALSE(open.app.is_switch_on());
    open.app.tap_switch();
    EXPECT_EQ(open.app.toast(), "Rings in 21 h 22 min");
    EXPECT_TRUE(open.is_snoozed());
}

TEST(snooze_goes_on_when_the_same_time_or_the_same_days_are_confirmed)
{
    SnoozedOnItsPage once;
    once.app.pick_time(7, 30);
    EXPECT_EQ(once.app.toast(), "Rings in 21 h 22 min");
    EXPECT_TRUE(once.app.is_switch_on());
    EXPECT_TRUE(once.is_snoozed());
    once.app.run(OpenApp::TOAST_MS);
    once.app.open_repeat();
    once.app.tap(once.app.row_with(once.app.second_page(), "Once"));
    EXPECT_EQ(once.app.toast(), "");
    EXPECT_TRUE(once.is_snoozed());
}

TEST(snooze_ends_with_another_time_and_both_are_said)
{
    SnoozedOnItsPage open;
    open.app.pick_time(8, 0);
    EXPECT_EQ(open.app.toast(), "Rings in 21 h 52 min\n" + CANCELLED);
    EXPECT_TRUE(open.is_over());
}

TEST(snooze_ends_with_other_days_and_both_are_said)
{
    SnoozedOnItsPage open({ 7, 30, WEEKENDS, true });
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Weekdays"));
    EXPECT_EQ(open.app.toast(), "Rings in 2 days 21 h\n" + CANCELLED);
    EXPECT_TRUE(open.is_over());
}

/* It has rung, so it is off, and the days switch it on. */
TEST(snooze_of_a_once_alarm_ends_with_its_first_days_and_both_are_said)
{
    SnoozedOnItsPage open;
    open.app.open_repeat();
    open.app.tap(open.app.row_with(open.app.second_page(), "Weekdays"));
    EXPECT_EQ(open.app.toast(), "Rings in 2 days 21 h\n" + CANCELLED);
    EXPECT_TRUE(open.is_over());
    EXPECT_TRUE(open.alarms.slots[1]->is_on);
}

TEST(snooze_ends_when_its_alarm_is_switched_off_and_is_said)
{
    SnoozedOnItsPage open({ 7, 30, WEEKDAYS, true });
    EXPECT_TRUE(open.app.is_switch_on());
    open.app.tap_switch();
    EXPECT_EQ(open.app.toast(), CANCELLED);
    EXPECT_TRUE(open.is_over());
}

TEST(snooze_ends_with_its_alarm_and_both_are_said_on_the_list)
{
    SnoozedOnItsPage open;
    open.app.hold(open.app.bin());
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    EXPECT_EQ(open.app.toast(), "Alarm deleted\n" + CANCELLED);
    EXPECT_TRUE(open.app.list() == Words{ "09:00 Weekends Off" });
}

TEST(snooze_ends_also_when_the_change_is_not_saved_and_both_are_said)
{
    static const struct { void (*change)(OpenApp &app); } CASES[] = {
        { [](OpenApp &app) { app.hold(app.bin()); } },
        { [](OpenApp &app) { app.tap_switch(); } },
        { [](OpenApp &app) { app.pick_time(8, 0); } },
        { [](OpenApp &app) { app.open_repeat(); app.tap(app.row_with(app.second_page(), "Weekends")); } },
    };
    for (const auto &one : CASES) {
        SnoozedOnItsPage open({ 7, 30, WEEKDAYS, true });
        open.alarms.can_save = false;
        one.change(open.app);
        EXPECT_EQ(open.app.toast(), "The change was not saved\n" + CANCELLED);
        EXPECT_TRUE(open.is_over());
    }
}

TEST(snooze_goes_on_when_another_alarm_is_changed_or_deleted)
{
    SnoozedOnItsPage open;
    open.app.back();
    open.app.open_row(0);
    open.app.pick_time(7, 30);
    EXPECT_EQ(open.app.toast(), "Rings in 21 h 21 min");
    EXPECT_TRUE(open.is_snoozed());
    open.app.run(OpenApp::TOAST_MS);
    open.app.hold(open.app.bin());
    EXPECT_EQ(open.app.toast(), "Alarm deleted");
    EXPECT_TRUE(open.is_snoozed());
}
#endif /* LVGL_HOST_TEST */
