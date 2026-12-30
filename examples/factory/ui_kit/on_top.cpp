#include "on_top.h"

#include <initializer_list>

/* As LVGL looks for what a finger presses (pointer_search_obj() in lv_indev.c). What is new counts at once, not from the next
 * frame. */
static lv_obj_t *pressed_by_finger_at(lv_display_t *display, lv_point_t point)
{
    for (lv_obj_t *const layer : { lv_display_get_layer_sys(display), lv_display_get_layer_top(display),
                                   lv_display_get_screen_active(display), lv_display_get_layer_bottom(display) }) {
        lv_obj_update_layout(layer);
        lv_obj_t *const found = lv_indev_search_obj(layer, &point);
        if (found) return found;
    }
    return nullptr;
}

bool ui_is_on_top_at(const lv_obj_t *widget, lv_point_t point)
{
    const lv_obj_t *part = pressed_by_finger_at(lv_obj_get_display(widget), point);
    while (part && part != widget) part = lv_obj_get_parent(part);
    return part != nullptr;
}
