/**
 * @file  value_rows.h
 * @brief Rows of the page that come and go with what is known.
 */
#pragma once

#include <lvgl.h>

namespace sd_card {

/* Each does something only if it changes what is there. row: as cards.h returns it. */
void show_value(lv_obj_t *row, const char *text);
void show_row(lv_obj_t *row);
void hide_row(lv_obj_t *row);

/* Returns the row. Throws std::bad_alloc. */
lv_obj_t *add_value(lv_obj_t *card, const char *icon, const char *title);

}   // namespace sd_card
