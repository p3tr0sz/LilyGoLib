/**
 * @file  dark_display_wiring.h
 * @brief Connects the dark display (shell/dark_display.h) to the backlight of the watch and to its open app.
 */
#pragma once

#include "shell/dark_screen.h"

/* The watch's one. Made with the first call, which needs LVGL. */
DarkDisplay &dark_display();

/* What the display comes back to when it goes dark now. */
uint8_t dark_display_level_before();

#ifndef ARDUINO
/* The simulator has no backlight: a black screen over everything instead. */
lv_obj_t *sim_create_black_screen(const char *hint);
void sim_remove_black_screen_of_dark_display();

/* The last light came with the fade, which on the watch takes up to 1.3 s: not for what has to be seen at once. */
bool sim_has_dark_display_faded_in();
#endif
