/**
 * @file  value_row.h
 * @brief Rows of a card that only show what is chosen or typed, "Channel  11 >", and open a page to change it: on a screen
 *        for fingers, where a dropdown or a text field in a row is too small.
 *
 * The dropdown or field stays as the control of the row, hidden. It holds the value, and its events tell the app.
 */
#pragma once

#include <lvgl.h>

/* The page for the control of a row that was tapped. title: of the row, or nullptr. */
using OpenRowPage = void (*)(lv_obj_t *row, const char *title, lv_obj_t *control);

/* nullptr: such a control lies in its row and is worked there. */
struct RowPages {
    OpenRowPage of_dropdown, of_text_field;
};

/* For the start of the firmware, before the first row: a board that needs no such pages does not have them in it. */
void ui_set_row_pages(const RowPages &pages);

/* For ui_create_card_item(). */
bool ui_is_value_row(lv_obj_t *control);
void ui_make_value_row(lv_obj_t *row, lv_obj_t *title, lv_obj_t *control);
