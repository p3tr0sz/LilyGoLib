/**
 * @file  ui_last_screen.h
 * @brief What the watch shows before it goes off, restarts or sleeps deeply: a picture and a line of text on black.
 */
#pragma once

#include <lvgl.h>

LV_IMAGE_DECLARE(img_poweroff);

/* Drawn at once, over everything. What is below stays as it is: the timers of the shell go on with it. A board that could not
 * sleep deletes it, as nobody could leave it otherwise. */
lv_obj_t *ui_show_last_screen(const char *text, const lv_image_dsc_t &picture = img_poweroff);

/* As "Power off" does on this board: the last screen, then the power goes. false: the power chip refuses, and the screen
 * is as before. true comes back only in the simulator, where the last screen stays. */
bool ui_switch_off(const lv_image_dsc_t &picture = img_poweroff);
void ui_say_not_switched_off();         /* a message */

/* The last screen, then the watch starts again. It comes back only in the simulator, where the last screen stays. */
void ui_restart();
