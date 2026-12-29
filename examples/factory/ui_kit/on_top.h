/**
 * @file  on_top.h
 * @brief Whether a finger still reaches a widget, or something has come over it since.
 */
#pragma once

#include <lvgl.h>

/* A finger that came down at `point` of the display now would press `widget` or a part of it. What takes no touch, such as
 * a toast, covers nothing. Only what a tap reaches counts, so it is false for a widget that is not clickable. */
bool ui_is_on_top_at(const lv_obj_t *widget, lv_point_t point);
