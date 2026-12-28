/**
 * @file  text_size.h
 * @brief How large the words in the rows of a card are, as chosen in the settings.
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

/* 0: as the screen has room for it, 1: small, 2: medium, 3: large. Medium and large are the same. For rows made from now on. */
void ui_set_font_size_pref(uint8_t pref);
uint8_t ui_get_font_size_pref(void);

bool ui_is_text_small();
/* The font of ui_caption_font() when it is; that of the page, as a new label has it, when not. */
void ui_use_chosen_text_size(lv_obj_t *label);
