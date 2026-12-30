/**
 * @file  last_screen.h
 * @brief What the watch shows before it goes off, restarts or sleeps deeply: a picture or a sign, and a line of text, on black.
 */
#pragma once

#include "ui_kit/owned.h"

/* Both are drawn at once, over everything. What is below stays as it is. nullptr: LVGL has no memory for it, and the person is not
 * told, as the watch ends anyway. */
OwnedObject show_last_screen(const char *text, const lv_font_t *font, const lv_image_dsc_t &picture);
/* With the sign of the Sleep button, two bars. */
OwnedObject show_sleep_screen(const char *text, const lv_font_t *font);
