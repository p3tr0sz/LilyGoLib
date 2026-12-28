/**
 * @file  tappable_row.h
 * @brief Rows of a card that open something: they light up under the finger.
 */
#pragma once

#include <lvgl.h>

/* `row`: from ui_create_card_item() or ui_create_card_info() (cards.h). A tap gives cb user_data, and a press of the
 * encoder does on boards that have one. cb: nullptr when somebody else listens. */
void ui_make_row_tappable(lv_obj_t *row, lv_event_cb_t cb, void *user_data);
