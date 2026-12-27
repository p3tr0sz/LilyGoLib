#if defined(LVGL_HOST_TEST)
/**
 * @file  ring_page_test.cpp
 * @brief With LVGL's own events: the page that covers everything while the timer or an alarm rings.
 */
#include "ringing_watch.h"

namespace {

const char ALARM_PAGE[] = LV_SYMBOL_BELL "|Alarm|07:01|Snooze 9 min|Stop|";

}   // namespace

TEST(ring_page_shows_the_alarm_lights_the_display_and_vibrates_until_stop)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.run(59 * 1000);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(s_told.wake_ups, 0);
    watch.run(2000);
    EXPECT_EQ(watch.shown(), ALARM_PAGE);
    EXPECT_EQ(s_told.wake_ups, 1);
    const int before = s_told.alerts;
    watch.run(12 * 1000);
    EXPECT_TRUE(s_told.alerts - before >= 9 && s_told.alerts - before <= 10);
    EXPECT_TRUE(lv_display_get_inactive_time(nullptr) <= 1500);
    watch.tap("Stop");
    EXPECT_EQ(watch.shown(), "");
    const int at_stop = s_told.alerts;
    watch.run(5000);
    EXPECT_EQ(s_told.alerts, at_stop);
    EXPECT_TRUE(s_told.notices.empty());
}

TEST(ring_page_vibrates_at_once_when_it_opens)
{
    RingingWatch watch;
    watch.countdown().start(1);
    watch.run(1000);
    EXPECT_EQ(s_told.alerts, 1);
}

/* A display that comes on slowly holds everything up, and nothing vibrates before it is on (haptics.h). */
TEST(ring_page_is_complete_when_it_lights_the_display_and_vibrates_after_that)
{
    RingingWatch watch;
    std::string shown;
    int alerts = -1;
    s_told.on_wake = [&] {
        shown = watch.shown();
        alerts = s_told.alerts;
    };
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
    EXPECT_EQ(shown, ALARM_PAGE);
    EXPECT_EQ(alerts, 0);
}

TEST(ring_page_snoozes_an_alarm_and_opens_again)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
    watch.tap("Snooze 9 min");
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(s_told.toasts, (std::vector<std::string>{ "Snoozed for 9 min" }));
    EXPECT_TRUE(watch.alarms().snoozed().has_value());
    watch.run(9 * A_MINUTE - 1000);
    EXPECT_EQ(watch.shown(), "");
    watch.run(1000);
    EXPECT_EQ(watch.shown(), ALARM_PAGE);
}

TEST(ring_page_promises_no_snooze_when_nothing_rings_any_more)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
    watch.ringing().stop();                     /* since the page looked last */
    watch.tap("Snooze 9 min");
    EXPECT_EQ(watch.shown(), "");
    EXPECT_TRUE(s_told.toasts.empty());
    EXPECT_FALSE(watch.alarms().snoozed().has_value());
}

TEST(ring_page_of_the_timer_shows_its_length_and_has_no_snooze)
{
    RingingWatch watch;
    watch.countdown().start(5);
    watch.run(5000);
    EXPECT_EQ(watch.shown(), LV_SYMBOL_BELL "|Timer done|00:05|Stop|");
    watch.tap("Stop");
    watch.countdown().start(3905);
    fake_ms() += 3905 * 1000;
    watch.run(250);
    EXPECT_EQ(watch.shown(), LV_SYMBOL_BELL "|Timer done|1:05:05|Stop|");
}

TEST(ring_page_closes_and_opens_anew_for_the_next_one)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.countdown().start(61);
    watch.run(63 * 1000);
    EXPECT_EQ(watch.shown(), ALARM_PAGE);
    watch.tap("Stop");
    watch.run(250);
    EXPECT_EQ(watch.shown(), LV_SYMBOL_BELL "|Timer done|01:01|Stop|");
    EXPECT_EQ(s_told.wake_ups, 2);
}

TEST(ring_nobody_answers_closes_and_leaves_a_notice)
{
    RingingWatch watch;
    s_told.can_notify = false;
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
    watch.run(A_MINUTE);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_TRUE(s_told.notices.empty());        /* another message was open */
    s_told.can_notify = true;
    watch.run(1000);
    EXPECT_EQ(s_told.notices, (std::vector<std::string>{ "Missed alarm: 07:01 rang for a minute." }));
    watch.countdown().start(300);
    watch.run(301 * 1000 + A_MINUTE);
    EXPECT_EQ(s_told.notices.size(), 2u);
    EXPECT_EQ(s_told.notices.back(), "Missed timer: 05:00 rang for a minute.");
}

TEST(ring_page_stays_while_an_app_opens_and_closes_below_it)
{
    RingingWatch watch;
    FakeHeap heap;
    AppHost host{ watch.stage, heap, NO_APPS };
    AppDescription app = fixture_app("below");
    watch.countdown().start(1);
    EXPECT_TRUE(host.open(app));
    watch.run(1000);
    const std::string page = LV_SYMBOL_BELL "|Timer done|00:01|Stop|";
    EXPECT_EQ(watch.shown(), page);
    host.close();
    watch.run(1000);
    EXPECT_EQ(watch.shown(), page);
    EXPECT_TRUE(host.open(app));
    watch.run(1000);
    EXPECT_EQ(watch.shown(), page);
    watch.tap("Stop");
    EXPECT_EQ(watch.shown(), "");
    host.close();
    watch.run(500);
}

TEST(ring_page_opens_while_an_app_is_built_and_while_it_closes)
{
    RingingWatch watch;
    FakeHeap heap;
    AppHost host{ watch.stage, heap, NO_APPS };
    AppDescription app = fixture_app("below");
    app.create = create_nosy;
    s_heard = Heard{};
    s_script = NosyScript{};
    watch.countdown().start(1);
    fake_ms() += 1000;
    s_script.on_build = [&watch] { watch.page.poll(); };
    EXPECT_TRUE(host.open(app));
    EXPECT_TRUE(watch.shown() != "");
    watch.run(500);
    watch.ringing().stop();
    watch.run(500);
    EXPECT_EQ(watch.shown(), "");

    watch.countdown().start(1);
    fake_ms() += 1000;
    s_script.on_end = [&watch] { watch.page.poll(); };
    host.close();
    watch.stage.screen.run(100);
    EXPECT_EQ(s_heard.destroyed, 1);
    EXPECT_TRUE(watch.shown() != "");
    watch.run(500);
    watch.tap("Stop");
    EXPECT_EQ(watch.shown(), "");
    EXPECT_TRUE(s_heard.after_the_end.empty());
    s_script = NosyScript{};
}

TEST(ring_page_keeps_taps_from_what_is_below)
{
    RingingWatch watch;
    watch.countdown().start(1);
    fake_ms() += 1000;
    watch.page.poll();
    lv_point_t corner = { 1, 1 };
    EXPECT_TRUE(lv_indev_search_obj(lv_layer_top(), &corner) != nullptr);   /* before the first frame, too */
    watch.put_finger_on(middle_of(watch.stage.launcher_icon));
    watch.lift_finger();
    EXPECT_EQ(watch.stage.icon_taps, 0);
}

TEST(ring_page_destroyed_while_it_rings_leaves_nothing_behind)
{
    {
        RingingWatch watch;
        watch.countdown().start(1);
        watch.run(1000);
        EXPECT_TRUE(watch.shown() != "");
    }
    EXPECT_EQ(texts_in(lv_layer_top()), "");
    const int before = s_told.alerts;
    ScriptedScreen::get().run(5000);
    EXPECT_EQ(s_told.alerts, before);
}
#endif /* LVGL_HOST_TEST */
