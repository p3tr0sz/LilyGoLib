/**
 * @file  running_view.h
 * @brief A timer that runs or is paused: a ring that empties around the time left, and the buttons to cancel it, to make it
 *        small and to pause it.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "ui_kit/digit_cells.h"

namespace timer {

struct RunningTaps {
    lv_event_cb_t cancel, make_small, pause_or_resume;
};

class RunningView {
public:
    /* Each tap gives user_data. Throws std::bad_alloc. */
    void build(lv_obj_t *column, const RunningTaps &taps, void *user_data);
    void show(const StartedTimer &timer);
    void take_theme_colors();

private:
    void build_ring(lv_obj_t *column);
    void build_buttons(lv_obj_t *column, const RunningTaps &taps, void *user_data);

    lv_obj_t *ring_ = nullptr;
    TimeCells time_;
    lv_obj_t *main_symbol_ = nullptr;       /* pause or play */
};

}   // namespace timer
