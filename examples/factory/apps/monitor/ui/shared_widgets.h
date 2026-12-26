/**
 * @file  shared_widgets.h
 * @brief The shared widgets and colours this app uses, which have no header in ui_kit/ yet. They are defined in
 *        ui_watch_pages.cpp and ui_text_update.cpp. Goes away once ui_kit/ declares them.
 */
#pragma once

#include "ui_kit/theme.h"

#include <lvgl.h>

/* Watch only. A short message at the bottom of the screen that goes away by itself. */
void ui_toast(const char *text);

/* Repaints only when the text is another one. */
void ui_label_set_text_if_changed(lv_obj_t *label, const char *text);

namespace look {

inline lv_color_t accent() { return UI_COLOR_ACCENT; }
inline lv_color_t text() { return UI_COLOR_TEXT_PRIMARY; }
inline lv_color_t quiet_text() { return lv_color_hex(0xA0A0A0); }
inline lv_color_t message() { return UI_COLOR_CARD_FOCUS; }
inline lv_color_t line() { return UI_COLOR_DIVIDER; }

}  // namespace look
