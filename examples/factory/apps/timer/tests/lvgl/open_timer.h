/**
 * @file  open_timer.h
 * @brief The screen of the app on a page of its own, worked with a finger, over a timer whose time the test sets.
 */
#pragma once

#include "apps/timer/tests/fake_countdown.h"
#include "apps/timer/ui/create_screen.h"
#include "ui_kit/feedback.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/back_button.h"

#include <string>
#include <vector>

namespace timer {

/* The labels that are not hidden, one after the other. */
inline std::vector<std::string> words_on(lv_obj_t *object)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return {};
    if (lv_obj_check_type(object, &lv_label_class)) return { whole_text(object) };
    std::vector<std::string> words;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        for (const std::string &word : words_on(lv_obj_get_child(object, i))) words.push_back(word);
    }
    return words;
}

inline std::string joined(const std::vector<std::string> &words)
{
    std::string text;
    for (const std::string &word : words) text += word;
    return text;
}

/* The app opened over `countdown`, which goes on when it closes. */
class OpenApp : public AppOnPage {
public:
    explicit OpenApp(FakeCountdowns &countdown)
    {
        s_felt = &felt;
        ui_set_feedback([](Feedback kind) { s_felt->push_back(kind); });
        AppInstance app = create_screen(countdown);
        power = app.power;
        theme = app.theme;
        open(std::move(app.screen));
    }
    ~OpenApp()
    {
        close();
        ui_set_feedback(nullptr);
    }

    /* The words on the page that is on top, without those of the title bar. */
    std::vector<std::string> words() { return words_on(page()); }
    bool shows_lengths() { return !lv_obj_has_flag(lengths(), LV_OBJ_FLAG_HIDDEN); }
    bool shows_ring() { return !lv_obj_has_flag(started(), LV_OBJ_FLAG_HIDDEN); }

    std::string time() { return joined(words_on(ring())); }
    lv_obj_t *ring() { return find_widget(started(), &lv_arc_class); }
    lv_obj_t *cancel_button() { return lv_obj_get_child(lv_obj_get_child(started(), 1), 0); }
    lv_obj_t *main_button() { return lv_obj_get_child(lv_obj_get_child(started(), 1), 2); }
    lv_obj_t *small_button() { return lv_obj_get_child(lv_obj_get_child(started(), 1), 1); }
    std::string main_symbol() { return joined(words_on(main_button())); }

    /* The button with exactly this text. */
    lv_obj_t *button(const char *text) { return lv_obj_get_parent(find_text(lengths(), text)); }
    lv_obj_t *recent_grid() { return lv_obj_get_child(lengths(), 2); }

    /* Of the list above the lengths. */
    lv_obj_t *row(size_t slot) { return lv_obj_get_child(lv_obj_get_child(lengths(), 0), static_cast<int32_t>(slot)); }
    lv_obj_t *row_button(size_t slot) { return lv_obj_get_child(row(slot), -1); }
    /* "05:00", its length and its symbol, one after the other; "" when no such timer was started. */
    std::string row_text(size_t slot) { return joined(words_on(row(slot))); }
    /* "Recent" and the lengths below it; nothing while it is hidden. */
    std::vector<std::string> recent() { return words_on(recent_grid()); }

    /* With a finger, once the page is scrolled to it, and only as far as that takes. */
    void tap(lv_obj_t *widget)
    {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        ScriptedScreen &screen = ScriptedScreen::get();
        screen.press(screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        screen.lift(screen.finger);
    }

    void open_custom()
    {
        tap(button("Custom"));
        run(SLIDE_MS);
    }
    bool is_custom_open() { return lv_obj_get_child_count(whole_page()) > 1; }
    lv_obj_t *custom_page() { return lv_obj_get_child(whole_page(), -1); }
    lv_obj_t *wheel(int32_t number)
    {
        lv_obj_t *const row = lv_obj_get_parent(find_widget(custom_page(), &lv_roller_class));
        return lv_obj_get_child_by_type(row, number, &lv_roller_class);
    }
    /* "0:05:00" */
    std::string wheels()
    {
        std::string text;
        for (int32_t i = 0; i < 3; i++) text += (i ? ":" : "") + std::to_string(lv_roller_get_selected(wheel(i)));
        return text;
    }
    void turn_wheels(uint32_t hours, uint32_t minutes, uint32_t seconds)
    {
        const uint32_t values[] = { hours, minutes, seconds };
        for (int32_t i = 0; i < 3; i++) lv_roller_set_selected(wheel(i), values[i], LV_ANIM_OFF);
    }
    lv_obj_t *play_pill() { return lv_obj_get_parent(find_text(custom_page(), LV_SYMBOL_PLAY)); }

    std::vector<Feedback> felt;
    PowerListener *power = nullptr;
    ThemeListener *theme = nullptr;

private:
    static constexpr uint32_t SLIDE_MS = 300;
    static inline std::vector<Feedback> *s_felt = nullptr;

    lv_obj_t *lengths() { return lv_obj_get_child(page(), 0); }
    lv_obj_t *started() { return lv_obj_get_child(page(), 1); }
};

struct OpenTimer {
    FakeCountdowns countdown;
    OpenApp app{ countdown };
    void close() { app.close(); }

    /* As the service does when it rings. */
    void end()
    {
        countdown.left = 0;
        countdown.now = CountdownState::Idle;
        app.run(250);
    }
};

/* With lengths there already. */
template <uint32_t... SECONDS> struct OpenWithRecent {
    FakeCountdowns countdown = [] {
        FakeCountdowns with_recent;
        with_recent.recent = { SECONDS... };
        return with_recent;
    }();
    OpenApp app{ countdown };
    void close() { app.close(); }
};

}   // namespace timer
