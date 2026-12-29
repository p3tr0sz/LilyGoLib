/**
 * @file  list_pill.h
 * @brief A row of the list, which is a pill by itself, and the grey words on it.
 */
#pragma once

#include <lvgl.h>

namespace alarms {

/* What is on it stands in a row, in the middle of its height. Both throw std::bad_alloc. */
lv_obj_t *add_list_pill(lv_obj_t *list);
lv_obj_t *add_small_label(lv_obj_t *parent);

/* Only a change: LVGL lays the page out and draws it again even when it stays. */
void show_if(lv_obj_t *widget, bool is_shown);

}   // namespace alarms
