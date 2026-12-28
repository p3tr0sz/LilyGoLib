/**
 * @file  styles.h
 * @brief The styles that the shared widgets have in common. LVGL keeps the address, so what has one follows a change of the
 *        theme on its own.
 */
#pragma once

#include <lvgl.h>

typedef struct {
    lv_style_t card;
    lv_style_t accent_btn;
    lv_style_t accent_focus_ring;       /* for what is filled with the accent already */
    lv_style_t focus_glow;
    lv_style_t accent_text;             /* text, and a shadow in the same colour */
    lv_style_t accent_shadow;           /* only the shadow, for a glow */
    lv_style_t slider_track;
    lv_style_t slider_knob;
} ui_styles_t;

/* Ready after ui_styles_init(), which does nothing from the second time on. */
extern ui_styles_t ui_styles;
void ui_styles_init(void);

/* The colours of theme.h as they are now, for every widget that has one of these styles. */
void ui_styles_refresh(void);

/* Whether cards and buttons lie flat on the page or stand out from it. It shows with the next ui_styles_refresh(). */
enum class CardLook { Flat, Lifted };
void ui_set_card_look(CardLook look);
/* As the card is now, for another style that is filled like one. */
void ui_style_as_card(lv_style_t *style);

/* The ring of ui_styles.accent_focus_ring, for a button filled with the accent. */
void ui_add_accent_focus_style(lv_obj_t *obj);
