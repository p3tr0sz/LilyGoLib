/**
 * @file  recent_buttons.h
 * @brief The last lengths a person picked, below the presets. Hidden while there is none.
 */
#pragma once

#include "apps/timer/application/timer_session.h"

#include <lvgl.h>

namespace timer {

class RecentButtons {
public:
    /* A tap gives `tapped` user_data, see length_buttons.h. Throws std::bad_alloc. */
    void build(lv_obj_t *parent, int32_t button_size, const RecentLengths &lengths, lv_event_cb_t tapped, void *user_data);
    /* Without memory for the new ones the old ones stay, and the person is told. Not from a tap on one of them. */
    void show(const RecentLengths &lengths);

private:
    void add_buttons(const RecentLengths &lengths);

    lv_obj_t *grid_ = nullptr;
    int32_t button_size_ = 0;
    lv_event_cb_t tapped_ = nullptr;
    void *user_data_ = nullptr;
    RecentLengths shown_{};
};

}   // namespace timer
