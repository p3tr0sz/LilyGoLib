/**
 * @file  page_move.h
 * @brief What lies under a page while a finger moves it aside (follow_finger.h): who shows it hears here when to.
 */
#pragma once

#include <lvgl.h>

/* Both go to the parent of the page, with the page as their parameter. A page that is deleted once it has slid out sends no
 * second one. */
lv_event_code_t ui_page_leaves_place_event();       /* what is under it begins to show */
lv_event_code_t ui_page_is_in_place_event();        /* it covers that again */

/* For an app that at times takes the way back for itself and shows something else on its page: the screen before the app must
 * not show under it then. content: of the page (page.h). */
void ui_back_stays_in_app_when(lv_obj_t *content, bool (*stays)());
bool ui_does_back_stay_in_app(lv_obj_t *page);
