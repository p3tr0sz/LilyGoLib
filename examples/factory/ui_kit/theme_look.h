/**
 * @file  theme_look.h
 * @brief Gives LVGL's own widgets the look of the shared ones: every button, switch or list that anybody makes has it from
 *        its first moment, and follows a change of the theme.
 */
#pragma once

/* For the start of the firmware, before the first widget and after ui_set_fonts(). */
void ui_install_theme();

/* The colours of theme.h as they are now, on everything that is on the screen. */
void ui_refresh_theme();
