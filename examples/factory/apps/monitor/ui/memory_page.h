/**
 * @file  memory_page.h
 * @brief The Monitor's memory page on the watch: free memory over the last day, requests that got none, and what each
 *        app leaves behind.
 */
#pragma once

#include <lvgl.h>

/* Slides the page over the one that holds `from`. It shows itself anew every few seconds and ends with its widgets,
 * whichever way they go. Without memory for it, a short message says so instead. */
void open_memory_page(lv_obj_t *from);
