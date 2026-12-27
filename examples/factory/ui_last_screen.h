/**
 * @file  ui_last_screen.h
 * @brief What the watch shows before it goes off, restarts or sleeps deeply: a picture and a line of text on black.
 */
#pragma once

#include <lvgl.h>

LV_IMAGE_DECLARE(img_poweroff);

/* Drawn at once. Returns the screen from before, which stays as it is: the timers of the shell go on with what is on it. */
lv_obj_t *ui_show_last_screen(const char *text, const lv_image_dsc_t &picture = img_poweroff);

/* As "Power off" does on this board: the last screen, then the power goes. Where hw_can_shutdown() says no it must not be
 * called. Returns in the simulator, and when the power chip refused. */
void ui_switch_off(const lv_image_dsc_t &picture = img_poweroff);

/* For a board that could not sleep: nobody could leave the last screen otherwise. */
void ui_leave_last_screen(lv_obj_t *screen_before);
