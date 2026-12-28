/**
 * @file  timer_screen.h
 * @brief The lengths to pick from, or the timer that runs. It only shows the timer, which goes on without it.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "core/app/app_instance.h"
#include "recent_buttons.h"
#include "running_view.h"
#include "ui_kit/owned.h"
#include "ui_kit/wheel_page.h"

namespace timer {

class TimerScreen final : public AppScreen, public ThemeListener, public PowerListener {
public:
    explicit TimerScreen(const TimerSession &session) : session_(session) {}

    void build(lv_obj_t *root) override;
    void theme_changed() override { running_.take_theme_colors(); }
    void screen_off() override;
    void screen_on() override { show(); }

private:
    static void length_cb(lv_event_t *event);
    static void custom_cb(lv_event_t *event);

    void build_lengths(lv_obj_t *page);
    void open_custom(lv_obj_t *from);
    void start_custom();
    void start(uint32_t seconds);
    void pause_or_resume();
    void cancel();
    void show();
    void change_view();

    TimerSession session_;
    /* One of the two columns is shown. */
    lv_obj_t *lengths_ = nullptr;           /* to start one: presets, recent lengths and "Custom" */
    lv_obj_t *started_ = nullptr;           /* runs or is paused */
    RecentButtons recent_;
    RunningView running_;
    WheelPage custom_{ [this] { start_custom(); } };
    OwnedTimer refresh_;                    /* stands while the time does, and while nobody sees it */
};

}   // namespace timer
