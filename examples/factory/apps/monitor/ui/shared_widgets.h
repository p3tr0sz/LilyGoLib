/**
 * @file  shared_widgets.h
 * @brief The shared page, cards, colours and fonts this app uses, which have no header in ui_kit/ yet. They are
 *        defined in ui_tools.cpp, ui_watch_pages.cpp, ui_text_update.cpp and src/font/. Goes away once ui_kit/
 *        declares them.
 */
#pragma once

#include <lvgl.h>

/* Slides a sub-page over the page that holds `from` and returns its content. Swiping right pops it. */
lv_obj_t *ui_push_page(lv_obj_t *from, const char *title);
void ui_pop_page(lv_obj_t *content);
/* A short message at the bottom of the screen that goes away by itself. */
void ui_toast(const char *text);

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title);
/* A name over a grey detail line, and a value on the right: the row's children are the column of the two, then the
 * value. */
lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title, const char *detail,
                                    const char *value, lv_color_t color, lv_event_cb_t callback, void *user_data);
/* Together with the divider under it. */
void ui_card_row_set_hidden(lv_obj_t *row, bool hidden);
/* Repaints only when the text is another one. */
void ui_label_set_text_if_changed(lv_obj_t *label, const char *text);

/* 0xRRGGBB of the theme in use. */
extern uint32_t ui_active_accent;

LV_FONT_DECLARE(font_latin_22)
LV_FONT_DECLARE(font_latin_48)

namespace look {

constexpr const lv_font_t *kCaptionFont = &font_latin_22;
constexpr const lv_font_t *kNumberFont = &font_latin_48;

inline lv_color_t accent() { return lv_color_hex(ui_active_accent); }
inline lv_color_t text() { return lv_color_white(); }
inline lv_color_t quiet_text() { return lv_color_hex(0xA0A0A0); }
inline lv_color_t line() { return lv_color_hex(0x333333); }

}  // namespace look
