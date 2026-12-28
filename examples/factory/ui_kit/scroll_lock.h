/**
 * @file  scroll_lock.h
 * @brief Nothing around a control scrolls while it is being turned or dragged.
 */
#pragma once

#include <lvgl.h>

/* Every parent of `control` that scrolls, until ui_unlock_scroll(). One control at a time: the one before is unlocked. */
void ui_lock_scroll_around(lv_obj_t *control);
void ui_unlock_scroll();
