/**
 * @file  fonts.h
 * @brief The fonts of the shared widgets, by what they are for: every board has its own size for each.
 */
#pragma once

#include <lvgl.h>

/* Explanations, axes and second lines. */
const lv_font_t *ui_caption_font();
/* Rows, and a word on a pill. */
const lv_font_t *ui_body_font();
/* Of a message over everything. */
const lv_font_t *ui_message_title_font();
const lv_font_t *ui_message_font();
/* A few words on a round button. */
const lv_font_t *ui_button_font();
/* An LV_SYMBOL_... that is a whole button, and what stands beside the digits of ui_clock_font(). */
const lv_font_t *ui_symbol_font();
/* The one number a card is about. */
const lv_font_t *ui_number_font();
/* Digits and the colon only: the time that fills the screen of the watch. */
const lv_font_t *ui_clock_font();
