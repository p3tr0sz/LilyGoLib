/**
 * @file  click_soon.h
 * @brief Presses a button for the person, from a callback of LVGL in which what the button does would be too much.
 */
#pragma once

#include <lvgl.h>

/* When LVGL works on its timers next, once however often it is asked for until then. Not when the button is deleted
 * first. */
void ui_click_soon(lv_obj_t *button);
