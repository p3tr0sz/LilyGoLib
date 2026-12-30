/**
 * @file  hasty_press.h
 * @brief A button that comes up under a finger: a second tap that was meant for what was there before does not press it.
 */
#pragma once

#include <lvgl.h>

/* From now on. The LV_EVENT_CLICKED handlers of `button`, also those added before, do not run for a press that begins in the
 * first half second, however long it lasts, by a finger, a key or an encoder. Going back (ui_enable_message_back()) works at
 * once. Uses LV_OBJ_FLAG_USER_1 of the button. */
void ui_ignore_hasty_presses(lv_obj_t *button);
