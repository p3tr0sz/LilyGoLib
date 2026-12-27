/**
 * @file  open_vibration.h
 * @brief The screen of the app on a page of its own, worked with a finger, over a motor that writes down what it hears.
 */
#pragma once

#include "apps/vibration/ui/vibration_screen.h"
#include "ui_kit/feedback.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

#include <string>

namespace vibration {

/* " 16" for an effect tried, " =16" for one chosen, " tap" and " play". */
class FakeHaptics final : public Haptics {
public:
    void play(Haptic kind) override { heard += kind == Haptic::Tap ? " tap" : " another"; }
    void play_tap_effect_although_off() override { heard += " play"; }
    uint8_t tap_effect() const override
    {
        if (has_no_memory) throw std::bad_alloc();
        return effect;
    }
    void try_tap_effect(uint8_t tried) override
    {
        effect = tried;
        heard += " " + std::to_string(tried);
    }
    bool choose_tap_effect(uint8_t chosen) override
    {
        effect = chosen;
        heard += " =" + std::to_string(chosen);
        return can_save;
    }
    bool is_on() const override { return true; }
    bool switch_on() override { return true; }
    bool switch_off() override { return true; }
    void mute() override {}
    void unmute() override {}

    std::string heard;
    uint8_t effect = 10;
    bool can_save = true;
    bool has_no_memory = false;         /* stops build() half-way */
};

/* The app opened over `haptics`, which stays when it closes. The shared widgets vibrate with it too, as on the watch. */
class OpenApp : public AppOnPage {
public:
    explicit OpenApp(FakeHaptics &haptics)
    {
        s_haptics = &haptics;
        ui_set_feedback([](Feedback kind) { s_haptics->play(kind == Feedback::Tap ? Haptic::Tap : Haptic::Alert); });
        open(create_vibration_screen(haptics, "The note."));
    }
    ~OpenApp()
    {
        close();
        ui_set_feedback(nullptr);
    }

    lv_obj_t *row() { return lv_obj_get_parent(find_text(page(), "Effect")); }
    std::string effect_in_row() { return lv_label_get_text(lv_obj_get_child(row(), -2)); }
    lv_obj_t *play_button() { return lv_obj_get_parent(find_text(page(), "Play")); }
    void tap_play() { tap(play_button()); }

    void open_effect()
    {
        tap(row());
        run(SLIDE_MS);
    }
    bool is_effect_open() { return lv_obj_get_child_count(whole_page()) > 1; }

    /* On the open page of the effect. */
    lv_obj_t *bar() { return find_widget(effect_page(), &lv_slider_class); }
    lv_obj_t *button(const char *symbol) { return lv_obj_get_parent(find_text(effect_page(), symbol)); }
    std::string effect_on_page() { return lv_label_get_text(lv_obj_get_child(lv_obj_get_parent(button(LV_SYMBOL_PLUS)), 1)); }

    void put_finger_on(lv_obj_t *widget)
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        screen().press(screen().finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    }
    void slide_finger(int32_t dx, int32_t dy) { screen().slide(screen().finger, dx, dy, 100); }
    void lift_finger() { screen().lift(screen().finger); }
    void tap(lv_obj_t *widget)
    {
        put_finger_on(widget);
        lift_finger();
    }
    /* From the middle of the bar; the finger stays on the screen. */
    void drag_bar(int32_t dx)
    {
        put_finger_on(bar());
        slide_finger(dx, 0);
    }

private:
    static constexpr uint32_t SLIDE_MS = 300;
    static inline FakeHaptics *s_haptics = nullptr;

    static ScriptedScreen &screen() { return ScriptedScreen::get(); }
    lv_obj_t *effect_page() { return lv_obj_get_child(whole_page(), -1); }
};

struct OpenVibration {
    FakeHaptics haptics;
    OpenApp app{ haptics };
    void close() { app.close(); }
};

}   // namespace vibration
