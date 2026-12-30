/**
 * @file  ui_app_list_page.h
 * @brief A level of the watch's app list, the categories or the apps of one: a title bar and the rows, without what is in them
 *        (ui_app_list.cpp).
 */
#pragma once

#include <lvgl.h>

#define APP_LIST_ROW_GAP       8

struct AppListPage {
    lv_obj_t *root;
    lv_obj_t *title;                /* the whole bar */
    lv_obj_t *title_label;
    lv_obj_t *time;
    lv_obj_t *scroll;               /* holds the rows. Those that stand for something have it as their user data */
    lv_obj_t *arrange_row;          /* the last row: "Arrange apps" or "Arrange categories" / "Done" */
    lv_obj_t *arrange_label;
    bool arranging;                 /* handles shown; dragging a handle moves its row */
    int32_t bar_offset;             /* our own scrollbar: px from the list's top, */
    int32_t bar_length;             /* and its length; 0 when the list fits */
    lv_color_t bar_color;           /* the accent outside the apps: the list also shows under one */
};

/* `page` stays where it is for as long as its widgets live. */
void app_list_page_create(AppListPage &page, lv_obj_t *parent);
/* After the rows have changed. */
void app_list_page_measure_bar(AppListPage &page);
void app_list_page_drop_pictures(const AppListPage &page);
/* The page is about to be covered: only the rows that can be seen when that is moved aside keep theirs. */
void app_list_page_drop_hidden_pictures(const AppListPage &page);
/* How far a row is from the visible area, in px (0 = on screen). */
int32_t app_list_page_row_distance(const AppListPage &page, const lv_obj_t *row);
