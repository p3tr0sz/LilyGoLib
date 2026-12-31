/**
 * @file  app_stage.h
 * @brief What the watch does around an app that opens or closes: radios, haptics, the crash note, the
 *        tile it is shown on. AppHost decides when; an implementation knows how.
 */
#pragma once

#include "core/app/app_description.h"
#include "core/app/app_instance.h"

class AppStage {
public:
    virtual bool is_ui_thread() = 0;        /* the one thread LVGL and the apps live on */
    virtual bool is_dark() = 0;             /* the display, while the watch goes on */
    virtual bool are_buttons_taken() = 0;   /* something lies over the open app, or waits for a button of the board itself */
    virtual bool is_locked() = 0;           /* the clock page of the locked screen is what is seen, and gets the buttons */
    virtual void button_left_over(AppButton button, ButtonPress press) = 0;     /* no app wanted this press */
    virtual void log_refused(const char *call, const char *reason) = 0;

    /* Runs the job on the UI thread once whatever runs now has returned. false: no memory for it. */
    virtual bool run_soon(void (*job)(void *), void *user_data) = 0;

    /* The empty tile an app is built on; nullptr while the screen is locked. */
    virtual lv_obj_t *area() = 0;

    virtual bool take_resources(const AppDescription &app) = 0;     /* false: the person was told why */
    /* There is too little memory for the app. Tells the person, and counts it as refused, not as closed: what
     * is given back after this belongs to an app that never opened. */
    virtual void say_refused(const AppDescription &app, const char *reason) = 0;
    virtual void before_build(const AppDescription &app) = 0;
    virtual void show_app() = 0;

    virtual void give_back_resources() = 0;
    virtual void show_launcher() = 0;
    /* The launcher is back after `total_ms`, longer than an app may take. `app_ms` of them went by until the app and its
     * page were gone, the rest on what was given back. */
    virtual void log_slow_closing(const AppDescription &app, uint32_t total_ms, uint32_t app_ms) = 0;

    /* The app threw. First the tile is emptied; once the launcher is back, the person is told. */
    virtual void clear_area() = 0;
    virtual void say_app_stopped(const AppDescription &app) = 0;

protected:
    ~AppStage() = default;
};
