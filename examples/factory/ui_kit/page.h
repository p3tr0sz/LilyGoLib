/**
 * @file  page.h
 * @brief The page every app is shown on: title bar, back and a scrolling area.
 */
#pragma once

/* LVGL's types by name only, so code that just passes a page along builds without it. */
typedef struct _lv_obj_t lv_obj_t;
typedef struct _lv_event_t lv_event_t;
typedef void (*lv_event_cb_t)(lv_event_t *e);

/* Returns the page's content area. back_cb: the back button was pressed or the page swiped away. */
lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb);
void ui_destroy_app_page(lv_obj_t *content);
