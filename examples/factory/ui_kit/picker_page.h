/**
 * @file  picker_page.h
 * @brief A page with one row for each choice of a dropdown and a check mark on the one in use. A tap takes another one and
 *        goes back.
 */
#pragma once

#include <lvgl.h>

/* An option that begins with this is no choice but the title of those below it. It counts among the options, so the numbers
 * of the others stay as they are in the dropdown. */
#define UI_PICKER_HEADER_PREFIX '\x1F'

/* An OpenRowPage (value_row.h). A new choice sends LV_EVENT_VALUE_CHANGED to the dropdown. Nothing for one that is disabled. */
void ui_open_picker_page(lv_obj_t *row, const char *title, lv_obj_t *dropdown);
