/**
 * @file  steps_screen.h
 * @brief Today's number and the last days, or a button when nobody counts. It only shows the counter, which goes on without it.
 */
#pragma once

#include "core/app/app_instance.h"
#include "day_bars.h"
#include "services/steps/steps.h"
#include "ui_kit/owned.h"

namespace steps {

class StepsScreen final : public AppScreen, public PowerListener {
public:
    explicit StepsScreen(StepCounter &counter) : counter_(counter) {}

    void build(lv_obj_t *root) override;
    void screen_off() override { lv_timer_pause(refresh_.get()); }
    void screen_on() override;

private:
    void build_switched_off(lv_obj_t *root);
    void switch_on();
    void show();

    StepCounter &counter_;
    lv_obj_t *today_ = nullptr;
    DayBars days_;                          /* hidden while the watch has no date */
    lv_obj_t *switched_off_ = nullptr;      /* in place of both */
    OwnedTimer refresh_;
};

}   // namespace steps
