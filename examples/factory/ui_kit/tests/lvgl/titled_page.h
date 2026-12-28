/**
 * @file  titled_page.h
 * @brief A page with a title bar, for the tests of its parts, and the time and the setting it gets.
 */
#pragma once

#include "board_of_test.h"
#include "scripted_screen.h"
#include "ui_kit/page.h"
#include "ui_kit/title_bar.h"
#include "ui_kit/widget_life.h"

/* While it lives, title bars show this time, and hide or not. */
class TitleBarsGet {
public:
    TitleBarsGet(int hour, int minute, bool hides = false)
    {
        s_hour = hour;
        s_minute = minute;
        s_hides = hides;
        ui_set_title_bar_source({ [](struct tm &now) { now.tm_hour = s_hour; now.tm_min = s_minute; }, [] { return s_hides; } });
    }
    ~TitleBarsGet() { ui_set_title_bar_source(before_); }
    TitleBarsGet(const TitleBarsGet &) = delete;
    TitleBarsGet &operator=(const TitleBarsGet &) = delete;

    static void set_time(int hour, int minute) { s_hour = hour; s_minute = minute; }

private:
    const TitleBarSource before_ = ui_title_bar_source();
    static inline int s_hour = 0, s_minute = 0;
    static inline bool s_hides = false;
};

inline int timers()
{
    int found = 0;
    for (lv_timer_t *timer = lv_timer_get_next(nullptr); timer; timer = lv_timer_get_next(timer)) found++;
    return found;
}

/* The first page on the screen, as an app has it. */
class TitledPage {
public:
    explicit TitledPage(const char *title = "Title", lv_event_cb_t back_cb = nullptr)
    {
        lv_group_set_default(screen.group);
        content = ui_create_app_page(lv_screen_active(), title, back_cb);
        page = static_cast<lv_obj_t *>(lv_obj_get_user_data(content));
        bar = lv_obj_get_child(page, 0);
        line = lv_obj_get_child(page, 1);
        screen.run(50);
    }
    ~TitledPage()
    {
        screen.finger.down = screen.keyboard.down = false;
        close();
        screen.run(100);
    }
    TitledPage(const TitledPage &) = delete;
    TitledPage &operator=(const TitledPage &) = delete;

    void close()
    {
        if (ui_exists(page)) lv_obj_delete(page);
    }

    static int32_t width() { return lv_display_get_horizontal_resolution(nullptr); }
    static int32_t height() { return lv_display_get_vertical_resolution(nullptr); }
    static lv_area_t place(lv_obj_t *widget)
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        return area;
    }

    lv_obj_t *back() const { return lv_obj_get_child(bar, 0); }
    lv_obj_t *title() const { return lv_obj_get_child(bar, 1); }
    lv_obj_t *time() const { return lv_obj_get_child(bar, 2); }         /* only on the watch */

    ScriptedScreen &screen = ScriptedScreen::get();
    lv_obj_t *content, *page, *bar, *line;
};
