/**
 * @file  lvgl_stage.h
 * @brief A stage with real LVGL: a tile on the scripted screen, on which AppHost opens and closes apps.
 */
#pragma once

#include "shell/app_stage.h"
#include "shell/cover.h"
#include "ui_kit/tests/lvgl/back_button.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

#include <functional>

class LvglStage final : public AppStage {
public:
    LvglStage();
    ~LvglStage();

    bool is_ui_thread() override { return true; }
    bool is_dark() override { return is_display_dark(); }
    bool are_buttons_taken() override { return is_app_covered() || is_button_awaited; }
    bool is_locked() override { return false; }
    void button_left_over(AppButton, ButtonPress) override {}
    void log_refused(const char *, const char *) override { refusals++; }
    bool run_soon(void (*job)(void *), void *user_data) override;

    lv_obj_t *area() override { return tile; }
    bool take_resources(const AppDescription &) override { return true; }
    void say_refused(const AppDescription &, const char *) override { refusals++; }
    void before_build(const AppDescription &) override;
    void show_app() override {}
    void give_back_resources() override {}
    void show_launcher() override;
    void log_slow_closing(const AppDescription &, uint32_t, uint32_t) override {}
    void clear_area() override { lv_obj_clean(tile); }
    void say_app_stopped(const AppDescription &) override { stopped++; }


    ScriptedScreen &screen;
    lv_obj_t *tile;
    lv_group_t *launcher_group;
    lv_obj_t *launcher_icon;            /* below the tile, focused whenever no app is open */
    int icon_taps = 0;
    int refusals = 0;
    int stopped = 0;
    std::function<bool()> is_display_dark = [] { return false; };
    bool is_button_awaited = false;
};
