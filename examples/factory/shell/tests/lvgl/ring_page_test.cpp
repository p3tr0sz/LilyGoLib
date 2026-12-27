#if defined(LVGL_HOST_TEST)
/**
 * @file  ring_page_test.cpp
 * @brief With LVGL's own events: the page that covers everything while the timer or an alarm rings.
 */
#include "nosy_app.h"

#include "services/clock/tests/fake_clock_parts.h"
#include "shell/ring_page.h"

#include <string>
#include <vector>

namespace {

struct Told {
    int wake_ups = 0;
    int alerts = 0;
    bool can_notify = true;
    std::vector<std::string> toasts, notices;
} s_told;

class CountingHaptics final : public Haptics {
public:
    void play(Haptic kind) override { s_told.alerts += kind == Haptic::Alert; }
    void play_tap_effect_although_off() override {}
    uint8_t tap_effect() const override { return DEFAULT_TAP_EFFECT; }
    bool choose_tap_effect(uint8_t) override { return true; }
    bool is_on() const override { return true; }
    bool switch_on() override { return true; }
    bool switch_off() override { return true; }
    void mute() override {}
    void unmute() override {}
};

lv_obj_t *create_pill(lv_obj_t *box, const char *, const char *text, lv_event_cb_t)
{
    lv_obj_t *row = lv_obj_create(box);
    lv_obj_set_size(row, LV_PCT(100), 60);
    lv_obj_t *button = lv_button_create(row);
    lv_obj_set_size(button, LV_PCT(100), LV_PCT(100));
    lv_label_set_text(lv_label_create(button), text);
    return row;
}

bool notify(const char *title, const char *text)
{
    if (s_told.can_notify) s_told.notices.push_back(std::string(title) + ": " + text);
    return s_told.can_notify;
}

/* All labels below `parent`, one after the other. */
std::string texts_in(lv_obj_t *parent)
{
    std::string texts;
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *child = lv_obj_get_child(parent, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_label_class)) texts += std::string(lv_label_get_text(child)) + "|";
        texts += texts_in(child);
    }
    return texts;
}

lv_obj_t *button_saying(lv_obj_t *parent, const char *text)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *child = lv_obj_get_child(parent, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_button_class) && texts_in(child) == std::string(text) + "|") return child;
        if (lv_obj_t *found = button_saying(child, text)) return found;
    }
    return nullptr;
}

struct RingingWatch : WatchWithAClock {
    RingingWatch() { s_told = Told{}; }

    /* The shell's timer: the clock of the service and that of LVGL go on together. */
    void run(uint32_t milliseconds)
    {
        for (uint32_t passed = 0; passed < milliseconds; passed += 250) {
            fake_ms() += 250;
            stage.screen.run(250);
            page.poll();
        }
    }

    std::string shown() { return texts_in(lv_layer_top()); }

    void tap(const char *text)
    {
        lv_obj_t *button = button_saying(lv_layer_top(), text);
        EXPECT_TRUE(button != nullptr);
        if (!button) return;
        lv_obj_update_layout(button);
        lv_area_t place;
        lv_obj_get_coords(button, &place);
        stage.screen.press(stage.screen.finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
        stage.screen.run(50);
        stage.screen.lift(stage.screen.finger);
        stage.screen.run(50);
    }

    LvglStage stage;
    CountingHaptics haptics;
    RingPage page{ { ringing(), haptics, [] { s_told.wake_ups++; }, [](const char *text) { s_told.toasts.push_back(text); },
                     notify, create_pill, LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT, 24 } };
};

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

TEST(ring_page_keeps_taps_from_what_is_below)
{
    RingingWatch watch;
    watch.countdown().start(1);
    watch.run(1000);
    const int before = watch.stage.icon_taps;
    lv_area_t place;
    lv_obj_get_coords(watch.stage.launcher_icon, &place);
    watch.stage.screen.press(watch.stage.screen.finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
    watch.stage.screen.run(50);
    watch.stage.screen.lift(watch.stage.screen.finger);
    watch.stage.screen.run(50);
    EXPECT_EQ(watch.stage.icon_taps, before);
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
