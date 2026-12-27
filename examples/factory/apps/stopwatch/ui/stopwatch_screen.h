/**
 * @file  stopwatch_screen.h
 * @brief The time, the two round buttons and the laps. It only shows the stopwatch, which goes on without it.
 */
#pragma once

#include "core/app/app_instance.h"
#include "lap_list.h"
#include "running_time.h"
#include "services/clock/clock.h"
#include "services/haptics/haptics.h"
#include "ui_kit/owned.h"

namespace stopwatch {

class StopwatchScreen final : public AppScreen, public PowerListener {
public:
    StopwatchScreen(LapStopwatch &stopwatch, Haptics &haptics) : stopwatch_(stopwatch), haptics_(haptics) {}

    void build(lv_obj_t *root) override;
    void screen_off() override;
    void screen_on() override;

private:
    void build_buttons(lv_obj_t *row);
    void start_or_pause();
    void lap_or_reset();
    void show();
    void show_buttons();

    LapStopwatch &stopwatch_;
    Haptics &haptics_;
    RunningTime time_;
    lv_obj_t *left_button_ = nullptr;       /* lap, or reset while paused */
    lv_obj_t *left_icon_ = nullptr;
    lv_obj_t *main_icon_ = nullptr;         /* play or pause */
    LapList laps_;
    OwnedTimer refresh_;                    /* stands while the time does, and while nobody sees it */
};

}   // namespace stopwatch
