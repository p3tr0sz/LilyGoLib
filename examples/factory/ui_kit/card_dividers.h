/**
 * @file  card_dividers.h
 * @brief The lines between the rows of a card.
 */
#pragma once

#include <lvgl.h>

/* For ui_create_card_item(), below the row it has just added. On the watch the line shows when another row follows. */
void ui_add_card_divider(lv_obj_t *card);

/* No line under this row, whatever follows. */
void ui_card_row_without_divider(lv_obj_t *row);
