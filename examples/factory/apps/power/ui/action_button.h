/**
 * @file  action_button.h
 * @brief A wide button with an icon, a title and a second line that says what it does, for boards with a small screen.
 */
#pragma once

#include <lvgl.h>

namespace power {

struct ActionTexts {
    const char *icon;               /* an LV_SYMBOL_... */
    const char *title;
    const char *detail;
};

/* The button, and its second line for a text that changes. */
struct ActionButton {
    lv_obj_t *button, *detail;
};

/* Filled with `color`: what the page is for. Both throw std::bad_alloc. */
ActionButton create_main_button(lv_obj_t *parent, const ActionTexts &texts, lv_color_t color);
/* Grey, with an icon in `icon_color`. */
ActionButton create_other_button(lv_obj_t *parent, const ActionTexts &texts, lv_color_t icon_color);

}   // namespace power
