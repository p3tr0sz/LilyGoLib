#include "fonts.h"

static UiFonts s_fonts = { LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT,
                           LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT,
                           LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT };

void ui_set_fonts(const UiFonts &fonts) { s_fonts = fonts; }

const lv_font_t *ui_caption_font() { return s_fonts.caption; }
const lv_font_t *ui_body_font() { return s_fonts.body; }
const lv_font_t *ui_message_title_font() { return s_fonts.message_title; }
const lv_font_t *ui_message_font() { return s_fonts.message; }
const lv_font_t *ui_button_font() { return s_fonts.button; }
const lv_font_t *ui_symbol_font() { return s_fonts.symbol; }
const lv_font_t *ui_number_font() { return s_fonts.number; }
const lv_font_t *ui_clock_font() { return s_fonts.clock; }
const lv_font_t *ui_swipe_arrow_font() { return s_fonts.swipe_arrow; }
const lv_font_t *ui_title_font() { return s_fonts.title; }
const lv_font_t *ui_back_arrow_font() { return s_fonts.back_arrow; }
const lv_font_t *ui_title_time_font() { return s_fonts.title_time; }
