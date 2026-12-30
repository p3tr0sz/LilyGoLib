/**
 * @file  long_press.h
 * @brief A finger that swipes slowly must not make a long press, which would end the swipe or lift a row of a list.
 */
#pragma once

#include <lvgl.h>

/* Until ui_allow_long_press(). */
void ui_hold_off_long_press(lv_indev_t *finger);
void ui_allow_long_press(lv_indev_t *finger);
