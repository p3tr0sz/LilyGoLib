/**
 * @file  made.h
 * @brief Stops building a screen when LVGL has no memory for a part of it.
 *
 * LVGL returns nullptr then, and most of its functions end the firmware when they are given one. An app
 * passes what it makes through ui_made(), and the shell closes an app whose build() throws. It cannot help
 * where LVGL checks its own memory: lv_timer_create(), lv_obj_add_event_cb() and setting a text or a style
 * end the firmware by themselves (lilygo_lv_assert_failed()).
 */
#pragma once

#include <new>

/* status_ = ui_made(lv_label_create(root)); */
template <typename Object> Object *ui_made(Object *object)
{
    if (!object) throw std::bad_alloc();
    return object;
}
