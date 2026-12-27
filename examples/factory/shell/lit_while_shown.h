/**
 * @file  lit_while_shown.h
 * @brief A page or a message of an old app that needs the display lit, tied to its widget: no way out can forget it.
 */
#pragma once

#include <lvgl.h>

/* The display does not go dark by itself until the widget is deleted, whoever deletes it. Without memory for that it does:
 * nobody is told, and a touch lights it. A new app has a ScreenStaysOn in its screen (services/display/) instead. */
void keep_display_lit_while_shown(lv_obj_t *widget);
