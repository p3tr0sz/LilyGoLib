/**
 * @file  page.h
 * @brief The page every app is shown on: title bar, back and a scrolling area, or just back.
 */
#pragma once

/* LVGL's types by name only, so code that just passes a page along builds without it. */
typedef struct _lv_obj_t lv_obj_t;
typedef struct _lv_event_t lv_event_t;
typedef void (*lv_event_cb_t)(lv_event_t *e);

/* Returns the page's content area. back_cb: the back button was pressed or the page swiped away. */
lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb);
/* The same without bar, title, margin or scrolling: the content is the whole parent. */
lv_obj_t *ui_create_bare_page(lv_obj_t *parent, lv_event_cb_t back_cb);
/* For either kind, by its content. */
void ui_destroy_app_page(lv_obj_t *content);

/* Ends focus, editing and every touch, for a page whose app is about to be destroyed: the widgets are told
 * now, while the app is there to hear it, and not when the page is deleted. No SubPage of the app says any more that
 * it was left. There is no default group after this, until the launcher sets its own. */
void ui_release_app_page(lv_obj_t *content);

/* Every other way back this board has clicks `back_btn` too: the swipe, or the back key. With touch the button
 * itself is hidden. For what makes a page; an app gets a page that has it. */
void ui_enable_page_back(lv_obj_t *page, lv_obj_t *back_btn);

/* The page that holds `object` is moving with the finger in a back swipe. As ui_enable_page_back(), from whoever knows the
 * board. */
bool ui_swipe_back_is_moving(lv_obj_t *object);

/* For the apps that are not rewritten yet; the others have SubPage (sub_page.h), which also asks for memory and says when
 * the page was left. Slides a page, laid out like an app's, over the page that holds `from`, and returns its content.
 * Every way back pops it. */
lv_obj_t *ui_push_page(lv_obj_t *from, const char *title);
void ui_pop_page(lv_obj_t *content);
