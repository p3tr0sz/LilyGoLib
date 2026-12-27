/**
 * @file  open_stopwatch.h
 * @brief The screen of the app on a page of its own, over a stopwatch whose time the test sets.
 */
#pragma once

#include "apps/stopwatch/ui/create_screen.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

#include <algorithm>
#include <string>
#include <vector>

LV_IMAGE_DECLARE(img_watch_lap);
LV_IMAGE_DECLARE(img_watch_reset);

namespace stopwatch {

class FakeStopwatch final : public LapStopwatch {
public:
    void start() override { is_running_ = true; }
    void pause() override { is_running_ = false; }
    void reset() override
    {
        is_running_ = false;
        ms = 0;
        laps.clear();
    }
    LapResult lap() override
    {
        if (!is_running_) return LapResult::NotRunning;
        if (laps.size() == MOST_LAPS) return LapResult::Full;
        laps.push_back(ms);
        return LapResult::Added;
    }

    bool is_running() const override { return is_running_; }
    uint64_t elapsed_ms() const override
    {
        times_read++;
        return ms;
    }
    size_t lap_count() const override { return laps.size(); }
    uint64_t elapsed_at_lap_ms(size_t index) const override { return index < laps.size() ? laps[index] : 0; }

    uint64_t ms = 0;
    std::vector<uint64_t> laps;
    mutable int times_read = 0;

private:
    bool is_running_ = false;
};

class FakeHaptics final : public Haptics {
public:
    void play(Haptic kind) override { played.push_back(kind); }
    void play_tap_effect_although_off() override {}
    uint8_t tap_effect() const override { return DEFAULT_TAP_EFFECT; }
    void try_tap_effect(uint8_t) override {}
    bool choose_tap_effect(uint8_t) override { return true; }
    bool is_on() const override { return true; }
    bool switch_on() override { return true; }
    bool switch_off() override { return true; }
    void mute() override {}
    void unmute() override {}

    std::vector<Haptic> played;
};

/* The labels a person sees, one after the other. */
inline std::string words_on(lv_obj_t *object)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return "";
    if (lv_obj_check_type(object, &lv_label_class)) return lv_label_get_text(object);
    std::string words;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) words += words_on(lv_obj_get_child(object, i));
    return words;
}

/* The app opened over `watch`, which goes on when it closes. */
class OpenApp : public AppOnPage {
public:
    explicit OpenApp(LapStopwatch &watch)
    {
        AppInstance app = create_screen(watch, haptics);
        power = app.power;
        open(std::move(app.screen));
    }
    ~OpenApp() { close(); }     /* it uses `haptics` */

    std::string time() { return words_on(lv_obj_get_child(page(), 0)); }
    lv_obj_t *hours_from_100() { return lv_obj_get_child(lv_obj_get_child(page(), 0), 0); }
    lv_obj_t *left_button() { return lv_obj_get_child(lv_obj_get_child(page(), 1), 0); }
    lv_obj_t *main_button() { return lv_obj_get_child(lv_obj_get_child(page(), 1), 1); }
    lv_obj_t *lap_card() { return lv_obj_get_child(page(), 2); }

    const void *left_picture() { return lv_image_get_src(lv_obj_get_child(left_button(), 0)); }
    std::string main_symbol() { return words_on(main_button()); }
    bool is_left_idle() { return lv_obj_has_state(left_button(), LV_STATE_DISABLED); }

    /* With a finger, so an idle button does nothing. */
    void tap(lv_obj_t *button)
    {
        lv_area_t area;
        lv_obj_get_coords(button, &area);
        ScriptedScreen &screen = ScriptedScreen::get();
        screen.press(screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        screen.lift(screen.finger);
    }
    void tap_left() { tap(left_button()); }
    void tap_main() { tap(main_button()); }

    /* From the top down, as a person sees them. */
    std::vector<std::string> laps()
    {
        std::vector<lv_obj_t *> rows;
        lv_obj_update_layout(lap_card());
        for (uint32_t i = 0; i < lv_obj_get_child_count(lap_card()); i++) rows.push_back(lv_obj_get_child(lap_card(), i));
        std::sort(rows.begin(), rows.end(), [](lv_obj_t *a, lv_obj_t *b) { return lv_obj_get_y(a) < lv_obj_get_y(b); });
        std::vector<std::string> words;
        for (lv_obj_t *row : rows) words.push_back(words_on(row));
        return words;
    }
    bool shows_laps() { return !lv_obj_has_flag(lap_card(), LV_OBJ_FLAG_HIDDEN); }

    FakeHaptics haptics;
    PowerListener *power = nullptr;
};

struct OpenStopwatch {
    FakeStopwatch watch;
    OpenApp app{ watch };
    void close() { app.close(); }

    void take_laps(size_t count)
    {
        for (size_t i = 0; i < count; i++) {
            watch.ms += 1000;
            app.tap_left();
        }
    }
};

}   // namespace stopwatch
