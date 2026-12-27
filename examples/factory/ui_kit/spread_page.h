/**
 * @file  spread_page.h
 * @brief The layout of a page with one control on it, such as a level or the wheels of a time.
 */
#pragma once

#include <lvgl.h>

/* Everything on `content` fits, so it does not scroll, and a drag only moves the control. */
void ui_spread_page(lv_obj_t *content);

/* A row on it, as wide as the page and without a look of its own. Its widgets share the width as `main` says. */
lv_obj_t *ui_create_plain_row(lv_obj_t *content, lv_flex_align_t main);
