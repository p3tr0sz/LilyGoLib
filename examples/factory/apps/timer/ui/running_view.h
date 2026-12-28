/**
 * @file  running_view.h
 * @brief A timer that runs or is paused: a ring that empties around the time left, and the buttons to cancel and pause it.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "ui_kit/digit_cells.h"

namespace timer {

class RunningView {
public:
    /* Each tap gives user_data. Throws std::bad_alloc. */
    void build(lv_obj_t *column, lv_event_cb_t cancel, lv_event_cb_t pause_or_resume, void *user_data);
    void show(const TimerSession &session);
    void take_theme_colors();

private:
    void build_ring(lv_obj_t *column);
    void build_buttons(lv_obj_t *column, lv_event_cb_t cancel, lv_event_cb_t pause_or_resume, void *user_data);

    lv_obj_t *ring_ = nullptr;
    TimeCells time_;
    lv_obj_t *main_symbol_ = nullptr;       /* pause or play */
};

}   // namespace timer
