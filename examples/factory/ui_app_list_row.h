/**
 * @file  ui_app_list_row.h
 * @brief How a row of the watch's app list looks, an app or a category (ui_app_list.cpp).
 */
#pragma once

#include <lvgl.h>

/* With one line of title and one of hint, or no hint; more lines make it higher. */
#define APP_LIST_ROW_H         88

/* Icon disc, the holder of its picture (ui_row_cache.cpp), the texts, and as the last child the drag handle, hidden until
 * arranging. The title goes on in the next line when it is long. hint: may be nullptr. */
lv_obj_t *app_list_row_create(lv_obj_t *parent, const lv_image_dsc_t *image, const char *category,
                              const char *title, const char *hint);
/* A text at the right end, behind all that is in the row. */
lv_obj_t *app_list_add_end_label(lv_obj_t *row, const char *text);
/* A hint is only that: it ends in dots after its second line. For a row that is laid out. */
void app_list_row_shorten_hint(lv_obj_t *row);
