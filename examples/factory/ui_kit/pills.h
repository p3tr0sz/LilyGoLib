/**
 * @file  pills.h
 * @brief One verb on a pill as wide as its card, 82 px high for a finger on the watch. ui_create_card_button()
 *        (cards.h) makes one there and a small button on the other boards.
 */
#pragma once

#include <lvgl.h>

/* Both are added below the rows of `card`, or of a page, and return the button. Its only child is the label, its parent
 * the row. A tap gives cb user_data; keys do not reach it. */
lv_obj_t *ui_create_action_pill(lv_obj_t *card, const char *verb, lv_event_cb_t cb, void *user_data);
/* For a verb that an LV_SYMBOL_... says by itself, such as a check mark below the wheels of a time. */
lv_obj_t *ui_create_icon_pill(lv_obj_t *card, const char *symbol, lv_event_cb_t cb, void *user_data);
