/**
 * @file  theme.h
 * @brief The colours of the theme in use. Cards and other shared widgets follow a change of theme on their
 *        own; what an app draws itself it colours again in ThemeListener::theme_changed().
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

/* 0xRRGGBB. Only read: ui_set_theme_colors() changes them. */
extern uint32_t ui_active_accent;
extern uint32_t ui_active_accent_dim;       /* pressed */
extern uint32_t ui_active_card_bg;
extern uint32_t ui_active_track;            /* of a slider or progress bar */

/* Of explanations and second lines: the same in every theme, but lighter on the large screen. */
lv_color_t ui_secondary_text_color();

#define UI_COLOR_BG           lv_color_black()
#define UI_COLOR_CARD_BG      lv_color_hex(ui_active_card_bg)
#define UI_COLOR_CARD_FOCUS   lv_color_hex(0x2A2A2A)
#define UI_COLOR_ACCENT       lv_color_hex(ui_active_accent)
#define UI_COLOR_ACCENT_DIM   lv_color_hex(ui_active_accent_dim)
#define UI_COLOR_ACCENT_FOCUS_BORDER lv_color_black()
#define UI_COLOR_ACCENT_FOCUS_OUTLINE lv_color_white()
#define UI_COLOR_WARNING      lv_color_hex(0xFF6B35)
#define UI_COLOR_ERROR        lv_color_hex(0xFF4444)    /* words that say what went wrong */
#define UI_COLOR_DANGER       lv_color_hex(0xE5484D)    /* a control that deletes or cancels */
/* Of the three ways to end the watch, in every theme and wherever they are offered. */
#define UI_COLOR_POWER_OFF    UI_COLOR_DANGER
#define UI_COLOR_SLEEP        lv_color_hex(0x2B7DE9)
#define UI_COLOR_RESTART      UI_COLOR_WARNING
#define UI_COLOR_TEXT_PRIMARY  lv_color_white()
#define UI_COLOR_TEXT_SECONDARY ui_secondary_text_color()
#define UI_COLOR_DIVIDER      lv_color_hex(0x333333)
#define UI_COLOR_TRACK        lv_color_hex(ui_active_track)
#define UI_COLOR_KNOB         lv_color_white()

/* A card, and a button filled with the accent. What has one follows a change of theme on its own. */
lv_style_t *ui_card_style();
lv_style_t *ui_accent_button_style();

struct ThemeColors {
    uint32_t accent, accent_dim, card_bg, track;
};

/* For the shell. What is made from now on has them; ui_refresh_theme() (theme_look.h) gives them to what is there. */
void ui_set_theme_colors(const ThemeColors &colors);
/* Of the open app, instead of that of the theme. */
void ui_set_accent(uint32_t accent, uint32_t accent_dim);
