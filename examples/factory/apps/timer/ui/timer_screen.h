/**
 * @file  timer_screen.h
 * @brief The timers that were started above the lengths to pick from, or one timer large. It only shows the timers, which go on
 *        without it.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "core/app/app_instance.h"
#include "recent_buttons.h"
#include "running_view.h"
#include "started_rows.h"
#include "ui_kit/owned.h"
#include "ui_kit/wheel_page.h"

namespace timer {

class TimerScreen final : public AppScreen, public ThemeListener, public PowerListener {
public:
    explicit TimerScreen(Countdowns &timers) : session_(timers) {}

    void build(lv_obj_t *root) override;
    void theme_changed() override { running_.take_theme_colors(); }
    void screen_off() override;
    void screen_on() override { show(); }

private:
    static void length_cb(lv_event_t *event);
    static void custom_cb(lv_event_t *event);
    static TimerScreen &self_of(lv_event_t *event) { return *static_cast<TimerScreen *>(lv_event_get_user_data(event)); }

    void build_lengths(lv_obj_t *page);
    void build_running(lv_obj_t *page);
    void open_custom(lv_obj_t *from);
    void start_custom();
    void start(uint32_t seconds);
    void pause_or_resume();
    void cancel();
    void look_at(size_t slot);
    void make_small();
    void pause_or_resume(size_t slot);
    void feel(const std::optional<StartedTimer> &changed);
    void show();
    void change_view(bool is_one_large);

    TimerSession session_;
    /* One of the two columns is shown. */
    lv_obj_t *lengths_ = nullptr;           /* below the started ones: presets, recent lengths and "Custom" */
    lv_obj_t *started_ = nullptr;           /* one that runs or is paused */
    StartedRows rows_;
    RecentButtons recent_;
    RunningView running_;
    WheelPage custom_{ [this] { start_custom(); } };
    OwnedTimer refresh_;                    /* stands while all timers do, and while nobody sees it */
};

}   // namespace timer
