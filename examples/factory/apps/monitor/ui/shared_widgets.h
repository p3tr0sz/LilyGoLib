/**
 * @file  shared_widgets.h
 * @brief The shared widgets, colours and fonts this app uses, which have no header in ui_kit/ yet. They are defined in
 *        ui_tools.cpp, ui_watch_pages.cpp, ui_text_update.cpp and src/font/. Goes away once ui_kit/ declares them.
 */
#pragma once

#include "ui_kit/theme.h"

#include <lvgl.h>

/* A short message at the bottom of the screen that goes away by itself. */
void ui_toast(const char *text);

/* A name over a grey detail line, and a value on the right: the row's children are the column of the two, then the
 * value. */
lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title, const char *detail,
                                    const char *value, lv_color_t color, lv_event_cb_t callback, void *user_data);
/* Repaints only when the text is another one. */
void ui_label_set_text_if_changed(lv_obj_t *label, const char *text);

LV_FONT_DECLARE(font_latin_22)
LV_FONT_DECLARE(font_latin_48)

namespace look {

constexpr const lv_font_t *kCaptionFont = &font_latin_22;
constexpr const lv_font_t *kNumberFont = &font_latin_48;

inline lv_color_t accent() { return UI_COLOR_ACCENT; }
inline lv_color_t text() { return UI_COLOR_TEXT_PRIMARY; }
inline lv_color_t quiet_text() { return lv_color_hex(0xA0A0A0); }
inline lv_color_t message() { return UI_COLOR_CARD_FOCUS; }
inline lv_color_t line() { return UI_COLOR_DIVIDER; }

}  // namespace look
