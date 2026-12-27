/**
 * @file  ringing_watch.h
 * @brief The ring page (shell/ring_page.*) on a watch whose time and finger the test moves, with everything it tells.
 */
#pragma once

#include "nosy_app.h"

#include "services/clock/tests/fake_clock_parts.h"
#include "shell/ring_page.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

struct Told {
    int wake_ups = 0;
    std::function<void()> on_wake = [] {};
    int alerts = 0;
    bool can_notify = true;
    std::vector<std::string> toasts, notices;
    std::map<std::string, std::string> list;            /* what stands in the list of notifications, by id */
};

inline Told s_told;

class CountingHaptics final : public Haptics {
public:
    void play(Haptic kind) override { s_told.alerts += kind == Haptic::Alert; }
    void play_tap_effect_although_off() override {}
    uint8_t tap_effect() const override { return DEFAULT_TAP_EFFECT; }
    void try_tap_effect(uint8_t) override {}
    bool choose_tap_effect(uint8_t) override { return true; }
    bool is_on() const override { return true; }
    bool switch_on() override { return true; }
    bool switch_off() override { return true; }
    void mute() override {}
    void unmute() override {}
};

/* As ui_create_card_action(): no key reaches the button. */
inline lv_obj_t *create_pill(lv_obj_t *box, const char *, const char *text, lv_event_cb_t)
{
    lv_obj_t *row = lv_obj_create(box);
    lv_obj_set_size(row, LV_PCT(100), 60);
    lv_obj_t *button = lv_button_create(row);
    lv_group_remove_obj(button);
    lv_obj_set_size(button, LV_PCT(100), LV_PCT(100));
    lv_label_set_text(lv_label_create(button), text);
    return row;
}

inline bool notify(const char *id, const char *title, const char *text)
{
    if (!s_told.can_notify) return false;
    s_told.notices.push_back(std::string(title) + ": " + text);
    s_told.list[*id ? id : "n" + std::to_string(s_told.notices.size())] = s_told.notices.back();
    return true;
}

/* All labels below `parent`, one after the other. */
inline std::string texts_in(lv_obj_t *parent)
{
    std::string texts;
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *child = lv_obj_get_child(parent, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_label_class)) texts += std::string(lv_label_get_text(child)) + "|";
        texts += texts_in(child);
    }
    return texts;
}

inline lv_obj_t *button_saying(lv_obj_t *parent, const char *text)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *child = lv_obj_get_child(parent, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_button_class) && texts_in(child) == std::string(text) + "|") return child;
        if (lv_obj_t *found = button_saying(child, text)) return found;
    }
    return nullptr;
}

inline lv_point_t middle_of(lv_obj_t *obj)
{
    lv_obj_update_layout(obj);
    lv_area_t place;
    lv_obj_get_coords(obj, &place);
    return { (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2 };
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

    void put_finger_on(lv_point_t place)
    {
        stage.screen.press(stage.screen.finger, place.x, place.y);
        stage.screen.run(50);
    }
    void put_finger_on(const char *text)
    {
        lv_obj_t *button = button_saying(lv_layer_top(), text);
        EXPECT_TRUE(button != nullptr);
        if (button) put_finger_on(middle_of(button));
    }
    void lift_finger()
    {
        stage.screen.lift(stage.screen.finger);
        stage.screen.run(50);
    }
    void tap(const char *text)
    {
        put_finger_on(text);
        lift_finger();
    }

    LvglStage stage;
    CountingHaptics haptics;
    RingPage page{ { ringing(), haptics, [] { s_told.wake_ups++; s_told.on_wake(); }, [](const char *text) { s_told.toasts.push_back(text); },
                     notify, [](const char *id) { s_told.list.erase(id); }, create_pill, LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT, 24 } };
};
