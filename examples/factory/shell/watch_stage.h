/**
 * @file  watch_stage.h
 * @brief The AppStage of the firmware: the launcher and the open app are two tiles of one screen, and this is what the watch
 *        does when it goes from one to the other. AppHost says when (app_host.h). UI thread only.
 */
#pragma once

#include "app_stage.h"

#include <lvgl.h>

#include <array>

/* What the start of the firmware has made. */
struct LauncherScreen {
    lv_obj_t *tiles = nullptr;              /* a tile view: the launcher, and below it the app. Hidden while the screen is locked */
    lv_group_t *launcher_keys = nullptr, *app_keys = nullptr;
    std::array<lv_timer_t *, 2> resting{};  /* stand still while an app is open; nullptr: none */
};

/* What only the firmware of a board knows. */
struct WatchStageParts {
    bool (*is_ui_thread)();
    bool (*is_dark)();                          /* the display, while the watch goes on */
    bool (*is_button_awaited)();                /* by a part of the watch that shows nothing over the app */
    void (*button_left_over)(AppButton button, ButtonPress press);              /* no app wanted this press */
    void (*wipe_in)(lv_dir_t from);             /* the tile that has just become the current one, from that side */
    void (*note_open_app)(const char *id);      /* to be named after a crash; nullptr: none is open */
    void (*wear_accent_of)(AppCategory category);
    void (*take_accent_off)();
    void (*launcher_shows)();                   /* it is about to, under the page of the app that a finger moves aside */
    void (*launcher_returns)();                 /* before it is seen: it shows what is right now */
    void (*say_refused)(const char *app_name, const char *reason);
    void (*say_stopped)(const char *app_name);
};

class WatchStage final : public AppStage {
public:
    explicit WatchStage(const WatchStageParts &parts) : parts_(parts) {}
    WatchStage(const WatchStage &) = delete;
    WatchStage &operator=(const WatchStage &) = delete;

    /* Once, when the launcher stands. Before that no app opens. */
    void start(const LauncherScreen &screen);

    bool is_ui_thread() override { return parts_.is_ui_thread(); }
    bool is_dark() override { return parts_.is_dark(); }
    bool are_buttons_taken() override;
    bool is_locked() override;
    void button_left_over(AppButton button, ButtonPress press) override { parts_.button_left_over(button, press); }
    void log_refused(const char *call, const char *reason) override;
    bool run_soon(void (*job)(void *), void *user_data) override;
    lv_obj_t *area() override;

    bool take_resources(const AppDescription &app) override;
    void say_refused(const AppDescription &app, const char *reason) override;
    void before_build(const AppDescription &app) override;
    void show_app() override;

    void give_back_resources() override;
    void show_launcher() override;
    void log_slow_closing(const AppDescription &app, uint32_t total_ms, uint32_t app_ms) override;

    void clear_area() override;
    void say_app_stopped(const AppDescription &app) override { parts_.say_stopped(app.name); }

private:
    lv_obj_t *app_tile() const;
    lv_obj_t *launcher_tile() const;
    void page_leaves_place(lv_obj_t *page);
    void take_launcher_from_under_app();
    void show_tile(uint32_t row, lv_dir_t from);

    const WatchStageParts parts_;
    LauncherScreen screen_;
    bool is_launcher_under_app_ = false;
};
