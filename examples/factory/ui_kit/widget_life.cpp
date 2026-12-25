#include "widget_life.h"

#include <lvgl_private.h>

bool ui_is_being_deleted(lv_obj_t *widget)
{
    while (widget && !widget->is_deleting) widget = lv_obj_get_parent(widget);
    return widget != nullptr;
}
