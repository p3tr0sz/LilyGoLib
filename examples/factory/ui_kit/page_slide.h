/**
 * @file  page_slide.h
 * @brief How a page comes over another one and goes again, on every board. For the parts of ui_kit that open pages; an
 *        app has a SubPage (sub_page.h).
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

/* The root of the page that `object` is on; nullptr when it is on none. */
lv_obj_t *ui_page_of(lv_obj_t *object);

/* What every way back clicks, on a page that slid in; hidden where there is touch. */
lv_obj_t *ui_page_back_button(lv_obj_t *page);

/* It slides away and is deleted then. */
bool ui_is_page_leaving(lv_obj_t *page);
/* The same without the slide, for one that is about to be deleted. */
void ui_mark_page_leaving(lv_obj_t *page);

/* From ui_release_app_page() on, for the page of the app and all that lie over it. */
bool ui_is_app_closing(lv_obj_t *page);
void ui_mark_app_closing(lv_obj_t *page);

/* The page of the app hears it at the end of ui_release_app_page(), when nothing on it has the focus or a finger any
 * more: the last moment at which the app and all its widgets are still there. For what waits for LVGL's next round. */
lv_event_code_t ui_app_closing_event();
/* The one that hears it, for a widget on it or on a page over it; the topmost parent of a widget on no page. */
lv_obj_t *ui_app_page_of(lv_obj_t *object);

/* Another page lies over it, and that one stays. */
bool ui_is_page_covered(lv_obj_t *page);

/* What a new page goes over: the page that holds `from`, or the one below when that is leaving or being deleted, by itself
 * or with a page it lies on. The screen when there is none. */
lv_obj_t *ui_page_to_cover(lv_obj_t *from);

/* A page laid out like an app's comes in from the right over ui_page_to_cover(from). Returns its content; the page is
 * its user data. back_cb gets the click of the back button. */
lv_obj_t *ui_slide_page_in(lv_obj_t *from, const char *title, lv_event_cb_t back_cb);

/* After delay_ms it slides out to the right and is deleted. From this call on it takes no taps. Does nothing to one that
 * is leaving. */
void ui_slide_page_out(lv_obj_t *page, uint32_t delay_ms);
