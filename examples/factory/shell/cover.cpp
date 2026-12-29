#include "cover.h"

#include <lvgl.h>

static bool is_cover(const lv_obj_t *widget)
{
    if (lv_obj_has_flag(widget, LV_OBJ_FLAG_HIDDEN) || !lv_obj_has_flag(widget, LV_OBJ_FLAG_CLICKABLE)) return false;
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    return place.x1 <= 0 && place.y1 <= 0 && place.x2 >= lv_display_get_horizontal_resolution(nullptr) - 1
        && place.y2 >= lv_display_get_vertical_resolution(nullptr) - 1;
}

bool is_app_covered()
{
    lv_obj_t *const layer = lv_layer_top();
    lv_obj_update_layout(layer);
    for (uint32_t i = 0; i < lv_obj_get_child_count(layer); i++) {
        if (is_cover(lv_obj_get_child(layer, static_cast<int32_t>(i)))) return true;
    }
    return false;
}
