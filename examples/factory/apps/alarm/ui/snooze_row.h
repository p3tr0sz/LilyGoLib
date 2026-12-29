/**
 * @file  snooze_row.h
 * @brief The alarm that rings again in a few minutes, above the others, with a button that ends its snooze. An alarm that
 *        rings once is "Off" in the list by then.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"

#include <lvgl.h>

namespace alarms {

class SnoozeRow {
public:
    /* Hidden at first. Only a tap on its button gives `cancel` user_data. Throws std::bad_alloc. */
    void build(lv_obj_t *list, lv_event_cb_t cancel, void *user_data);
    void show(const std::optional<Snooze> &snooze);

private:
    void build_words();

    lv_obj_t *pill_ = nullptr, *which_ = nullptr, *when_ = nullptr;
};

}   // namespace alarms
