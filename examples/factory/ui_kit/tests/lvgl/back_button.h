/**
 * @file  back_button.h
 * @brief What every way back clicks, for tests that need no finger or key for it: those are in back_swipe_test.cpp and
 *        back_key_test.cpp.
 */
#pragma once

#include "scripted_screen.h"
#include "ui_kit/message_view.h"
#include "ui_kit/page_slide.h"

#include <initializer_list>

/* On this page. */
inline lv_obj_t *back_button_of(lv_obj_t *page)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(page); i++) {       /* a bare page has no bar for it */
        lv_obj_t *const child = lv_obj_get_child(page, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_button_class)) return child;
    }
    return ui_page_back_button(page);
}

/* On the page or the message that came last, also when it is leaving already. */
inline lv_obj_t *last_back_button()
{
    struct Last { lv_obj_t *page = nullptr, *message = nullptr; } last;
    for (lv_obj_t *from : { lv_screen_active(), lv_layer_top() }) {
        lv_obj_tree_walk(from, [](lv_obj_t *object, void *found) {
            if (ui_page_of(object) == object) static_cast<Last *>(found)->page = object;
            if (lv_obj_check_type(object, &lv_msgbox_class)) static_cast<Last *>(found)->message = object;
            return LV_OBJ_TREE_WALK_NEXT;
        }, &last);
    }
    if (last.message) return ui_message_button(last.message, lv_obj_get_child_count(lv_msgbox_get_footer(last.message)) - 1);
    return back_button_of(last.page);
}

inline void go_back() { lv_obj_send_event(last_back_button(), LV_EVENT_CLICKED, nullptr); }
