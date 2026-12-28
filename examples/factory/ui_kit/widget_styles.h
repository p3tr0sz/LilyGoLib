/**
 * @file  widget_styles.h
 * @brief How LVGL's own buttons, switches, dropdowns, lists and menus look here. For styles.cpp and theme_look.cpp.
 */
#pragma once

#include <lvgl.h>

struct WidgetStyles {
    lv_style_t button, button_pressed;
    lv_style_t switch_off, switch_on, switch_knob;
    lv_style_t dropdown;                /* and the list that it opens */
    lv_style_t list, menu_page;
};

extern WidgetStyles ui_widget_styles;

/* Once, from ui_styles_init(). */
void ui_widget_styles_init();
/* With each change of the theme, from ui_styles_refresh(). */
void ui_color_widget_styles();
