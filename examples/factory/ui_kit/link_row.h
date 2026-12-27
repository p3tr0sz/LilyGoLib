/**
 * @file  link_row.h
 * @brief A row of a card that shows a value and opens a page for it, "Time  07:30 >".
 */
#pragma once

#include <lvgl.h>

/* As ui_create_card_info() (cards.h) and ui_make_row_tappable() (tappable_row.h), with the value in grey. A value too long
 * for the row ends in dots, nullptr shows "--". Returns the row. Throws std::bad_alloc. */
lv_obj_t *ui_create_link_row(lv_obj_t *card, const char *icon, const char *title, const char *value, lv_event_cb_t cb,
                             void *user_data);
void ui_set_link_value(lv_obj_t *row, const char *value);
