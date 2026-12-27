/**
 * @file  level_on_page.h
 * @brief The open page of a level, worked as a person does, and an owner that writes down what it hears.
 */
#pragma once

#include "app_on_page.h"
#include "app_page.h"
#include "ui_kit/feedback.h"
#include "ui_kit/level_page.h"

#include <string>

static constexpr LevelScale EFFECTS = { 1, 117 };       /* a tap on plus adds 6 */

/* " 16" for each value tried, " =16" for one let go. */
struct LevelOwner {
    std::string heard;
    LevelPage page{ { [this](int32_t value) { heard += " " + std::to_string(value); },
                      [this](int32_t value) { heard += " =" + std::to_string(value); } } };

    bool open(AppPage &app, int32_t value = 10)
    {
        const bool is_open = page.open(app.button, "Effect", EFFECTS, value);
        app.screen.run(SLIDE_MS);
        return is_open;
    }
};

/* What lies on the page opened last. Look for it again after another one opened. */
struct LevelWidgets {
    explicit LevelWidgets(const AppPage &app, lv_obj_t *app_page) : screen(app.screen)
    {
        lv_obj_t *const page = lv_obj_get_child(app_page, -1);
        bar = find_widget(page, &lv_slider_class);
        plus = lv_obj_get_parent(find_text(page, LV_SYMBOL_PLUS));
        minus = lv_obj_get_parent(find_text(page, LV_SYMBOL_MINUS));
        number = lv_obj_get_child(lv_obj_get_parent(plus), 1);
    }
    explicit LevelWidgets(AppPage &app) : LevelWidgets(app, app.page()) {}

    void press(lv_obj_t *widget) const
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        screen.press(screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    }
    void lift() const { screen.lift(screen.finger); }
    void tap(lv_obj_t *widget) const
    {
        press(widget);
        lift();
    }
    /* The finger comes down on the knob and stays on the screen. */
    void drag(int32_t dx) const
    {
        lv_area_t area;
        lv_obj_get_coords(bar, &area);
        const int32_t length = area.x2 - area.x1, value = lv_slider_get_value(bar) - lv_slider_get_min_value(bar);
        const int32_t range = lv_slider_get_max_value(bar) - lv_slider_get_min_value(bar);
        screen.press(screen.finger, area.x1 + length * value / range, (area.y1 + area.y2) / 2);
        screen.slide(screen.finger, dx, 0, 100);
    }
    void key(uint32_t key) const
    {
        lv_group_focus_obj(bar);
        lv_group_send_data(screen.group, key);
    }
    std::string text() const { return lv_label_get_text(number); }

    ScriptedScreen &screen;
    lv_obj_t *bar, *plus, *minus, *number;
};

/* Counts what is felt while it lives. */
struct Felt {
    Felt()
    {
        taps() = 0;
        ui_set_feedback([](Feedback kind) { taps() += kind == Feedback::Tap ? 1 : 100; });
    }
    ~Felt() { ui_set_feedback(nullptr); }
    static int &taps()
    {
        static int count = 0;
        return count;
    }
};

/* The last value of `heard`, as it was let go: " =46" for " 40 46 =46". */
inline std::string end_of(const std::string &heard)
{
    const size_t last = heard.rfind(' ');
    return last == std::string::npos ? "" : heard.substr(last);
}
inline int times_let_go(const std::string &heard)
{
    int times = 0;
    for (char letter : heard) times += letter == '=';
    return times;
}
