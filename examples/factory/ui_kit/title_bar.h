/**
 * @file  title_bar.h
 * @brief The bar on top of a page: back, the title and, on the watch, which has no status bar, the time below it.
 */
#pragma once

#include <lvgl.h>

#include <time.h>

struct TitleBar {
    lv_obj_t *bar, *back;
    lv_obj_t *divider;          /* the line under it, on the page itself */
};

/* back_cb gets LV_EVENT_CLICKED of the back button; it may be nullptr. The title is on one line and ends in dots when it is
 * too long for the watch. */
TitleBar ui_create_title_bar(lv_obj_t *page, const char *title, lv_event_cb_t back_cb);

/* How much of the page the bar and its line take. */
int32_t ui_title_bar_height();

/* What the bars get from the firmware. Both are given. */
struct TitleBarSource {
    void (*read_time)(struct tm &now);
    bool (*hides)();            /* whether the bar of a new page goes when nobody needs it (title_bar_hiding.h) */
};

/* For the start of the firmware, before the first page. Until then it is midnight and the bar stays. */
void ui_set_title_bar_source(const TitleBarSource &source);
const TitleBarSource &ui_title_bar_source();
