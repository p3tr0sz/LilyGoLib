#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app closed from every state and with every page open, and pages that get no memory.
 */
#include "open_alarm.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

using namespace alarms;

namespace {

/* One that rang once and is snoozed, and one with days. */
struct Opened : OpenAlarm {
    Opened() : OpenAlarm({ Alarm{ 7, 30, 0, true }, Alarm{ 9, 0, WEEKENDS, true } }) { ring_and_snooze(0); }
};

struct Way {
    const char *name;
    void (*go)(OpenApp &app);
};

const Way WAYS[] = {
    { "the list", [](OpenApp &) {} },
    { "the dark", [](OpenApp &app) { app.power->screen_off(); } },
    { "a finger on the snooze", [](OpenApp &app) { app.press(app.cancel_button()); } },
    { "after the snooze", [](OpenApp &app) { app.tap(app.cancel_button()); } },
    { "a new alarm", [](OpenApp &app) { app.tap_and_wait(app.plus()); } },
    { "after a new alarm", [](OpenApp &app) { app.tap_and_wait(app.plus()); app.pick(app.alarm_page(), 1, 2); } },
    { "an alarm on its way", [](OpenApp &app) { app.tap(app.row(1)); } },
    { "an alarm", [](OpenApp &app) { app.open_row(1); } },
    { "an alarm in the dark", [](OpenApp &app) { app.open_row(1); app.power->screen_off(); } },
    { "its time", [](OpenApp &app) { app.open_row(1); app.tap_and_wait(app.row_with(app.alarm_page(), "Time")); } },
    { "after its time", [](OpenApp &app) { app.open_row(1); app.pick_time(3, 4); } },
    { "its days", [](OpenApp &app) { app.open_row(1); app.open_repeat(); } },
    { "its days, changed", [](OpenApp &app) {
        app.open_row(1);
        app.open_repeat();
        app.tap(app.row_with(app.second_page(), "Weekdays"));
    } },
    { "a finger on the bin", [](OpenApp &app) { app.open_row(1); app.press(app.bin()); app.run(300); } },
    { "after the bin", [](OpenApp &app) { app.open_row(1); app.hold(app.bin()); } },
};

}   // namespace

TEST(alarm_closes_properly_from_every_state)
{
    for (const Way &way : WAYS) {
        const bool is_proper = closes_properly<Opened>([&](Opened &open) {
            way.go(open.app);
            open.app.run(OpenApp::TOAST_MS);
            ScriptedScreen::get().finger.down = false;
        });
        if (!is_proper) printf("       from: %s\n", way.name);
        EXPECT_TRUE(is_proper);
    }
}

/* The slide or the toast is still there; the toast goes by itself. */
TEST(alarm_closes_in_the_middle_of_a_change)
{
    { Opened first; }       /* what LVGL and the kit make once and keep */
    const LeftBehind before = LeftBehind::now();
    for (const Way &way : WAYS) {
        {
            Opened open;
            way.go(open.app);
            open.close();
            ScriptedScreen::get().finger.down = false;
        }
        EXPECT_EQ(LeftBehind::now().widgets, before.widgets);
        EXPECT_EQ(LeftBehind::now().timers, before.timers);
    }
}

TEST(alarm_leaves_the_alarms_and_the_snooze_as_they_are)
{
    Opened open;
    open.close();
    EXPECT_TRUE(open.alarms.snooze.has_value());
    EXPECT_TRUE(is_same(*open.alarms.slots[1], { 9, 0, WEEKENDS, true }));
    EXPECT_EQ(open.alarms.writes, 0);
}

/* The words of the wheels are made anew each time, and nothing may be thrown through LVGL. */
TEST(alarm_pages_without_memory_do_not_open_and_say_so)
{
    Opened open;
    const auto refused = [&](lv_obj_t *widget) {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        LvglShortage enough_for_a_message;
        enough_for_a_message.allow(16 * 1024);
        lv_obj_send_event(widget, LV_EVENT_CLICKED, nullptr);
        return enough_for_a_message.refused() == 0 && open.app.toast() == "Not enough memory";
    };
    EXPECT_TRUE(refused(open.app.plus()));
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    EXPECT_TRUE(refused(open.app.row(1)));
    EXPECT_TRUE(open.app.alarm_page() == nullptr);
    open.app.open_row(1);
    EXPECT_TRUE(refused(open.app.row_with(open.app.alarm_page(), "Time")));
    EXPECT_TRUE(refused(open.app.row_with(open.app.alarm_page(), "Repeat")));
    EXPECT_TRUE(open.app.second_page() == nullptr);
    open.app.pick_time(5, 6);
    EXPECT_TRUE(is_same(*open.alarms.slots[1], { 5, 6, WEEKENDS, true }));
}

/* An encoder may still click a row below the page. */
TEST(alarm_page_that_stays_as_another_gets_no_memory_keeps_its_alarm)
{
    Opened open;
    open.app.open_row(1);
    {
        LvglShortage enough_for_a_message;
        enough_for_a_message.allow(16 * 1024);
        lv_obj_send_event(open.app.row(0), LV_EVENT_CLICKED, nullptr);
    }
    open.app.run(OpenApp::TOAST_MS);
    open.app.hold(open.app.bin());
    EXPECT_TRUE(open.alarms.slots[0].has_value());
    EXPECT_FALSE(open.alarms.slots[1].has_value());
}

TEST(alarm_pages_stay_within_the_room_they_ask_for)
{
    Opened open;
    const auto held_by = [&](lv_obj_t *widget) {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        LvglShortage plenty;
        plenty.allow(256 * 1024);
        lv_obj_send_event(widget, LV_EVENT_CLICKED, nullptr);
        open.app.run(OpenApp::SLIDE_MS);
        return plenty.most_held();
    };
    EXPECT_TRUE(held_by(open.app.row(1)) < SubPage::ROOM);
    EXPECT_TRUE(held_by(open.app.row_with(open.app.alarm_page(), "Repeat")) < SubPage::ROOM);
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(alarm_without_memory_for_its_list_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    FakeAlarms alarms;
    lv_obj_t *const page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    const LeftBehind before = LeftBehind::now();
    AppInstance app = create_screen(AlarmEditing(alarms, []() -> std::optional<int64_t> { return std::nullopt; }));
    bool has_thrown = false;
    try {
        LvglShortage nothing_left;
        app.screen->build(page);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    EXPECT_TRUE(has_thrown);
    app.screen.reset();
    EXPECT_EQ(LeftBehind::now().timers, before.timers);
    lv_obj_delete(page);
}
#endif /* LVGL_HOST_TEST */
