/**
 * @file  memory_page.h
 * @brief The Monitor's memory page on the watch: free memory over the last day, requests that got none, and what each
 *        app leaves behind.
 */
#pragma once

#include "memory_graph_view.h"
#include "row_list.h"
#include "ui_kit/owned.h"
#include "ui_kit/sub_page.h"

#include <lvgl.h>

struct MemoryPageData;

/* Belongs to the app: the page is gone when this is. */
class MemoryPage {
public:
    /* Slides the page over the one that holds `from`. It shows itself anew every few seconds until it is left. Without
     * memory for it, a short message says so instead. */
    void open(lv_obj_t *from);

private:
    static void refresh_cb(lv_timer_t *timer);
    void build(lv_obj_t *content, const MemoryPageData &data);
    void build_graph_card(lv_obj_t *content);
    void refresh();
    void show(const MemoryPageData &data);
    void show_failures(const MemoryPageData &data);
    void show_apps(const MemoryPageData &data);

    lv_obj_t *busy_ = nullptr;
    lv_obj_t *free_ = nullptr;
    lv_obj_t *largest_ = nullptr;
    MemoryGraphView graph_;
    lv_obj_t *lowest_ = nullptr;
    lv_obj_t *no_failures_ = nullptr;
    lv_obj_t *about_failures_ = nullptr;
    lv_obj_t *not_recorded_ = nullptr;
    RowList failures_;
    lv_obj_t *no_apps_ = nullptr;
    lv_obj_t *about_apps_ = nullptr;
    RowList apps_;
    OwnedTimer refresh_;
    SubPage page_{ [this] { refresh_.reset(); } };      /* last, so it goes before what its widgets and `left` use */
};
