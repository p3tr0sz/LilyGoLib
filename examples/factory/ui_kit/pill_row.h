/**
 * @file  pill_row.h
 * @brief A row that is a pill by itself, on no card, as in the list of the apps: for menus and lists of choices on the watch.
 */
#pragma once

#include <lvgl.h>

constexpr int32_t UI_PILL_ROW_HEIGHT = 88, UI_PILL_ROW_DISC = 52;

lv_obj_t *ui_create_pill_row(lv_obj_t *parent);
/* In what is left of the row, which grows when the text needs more than one line. */
lv_obj_t *ui_add_pill_row_text(lv_obj_t *row, const char *text);
