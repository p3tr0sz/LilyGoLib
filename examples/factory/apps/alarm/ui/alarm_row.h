/**
 * @file  alarm_row.h
 * @brief One alarm in the list, "07:30  Weekdays  On". It is there for each slot and hidden while the slot is free, so that a
 *        new alarm needs no memory for its row.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"

#include <lvgl.h>

namespace alarms {

class AlarmRow {
public:
    /* Hidden at first. A tap gives `tapped` user_data. Throws std::bad_alloc. */
    void build(lv_obj_t *list, lv_event_cb_t tapped, void *user_data);
    void show(const std::optional<Alarm> &alarm);
    const lv_obj_t *widget() const { return pill_; }

private:
    void show_state(bool is_on);

    lv_obj_t *pill_ = nullptr, *time_ = nullptr, *repeat_ = nullptr, *state_ = nullptr;
    std::optional<Alarm> shown_;
};

}   // namespace alarms
