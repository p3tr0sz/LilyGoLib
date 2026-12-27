#include "widget_life.h"

#include <lvgl_private.h>

bool ui_exists(const lv_obj_t *widget)
{
    if (!widget) return false;
    struct Search {
        const lv_obj_t *widget;
        bool is_found;
    } search{ widget, false };
    /* The end is only the end of one screen, the next ones follow. */
    lv_obj_tree_walk(nullptr, [](lv_obj_t *candidate, void *data) {
        Search &search = *static_cast<Search *>(data);
        if (candidate == search.widget) search.is_found = true;
        return search.is_found ? LV_OBJ_TREE_WALK_END : LV_OBJ_TREE_WALK_NEXT;
    }, &search);
    return search.is_found;
}

bool ui_is_being_deleted(lv_obj_t *widget)
{
    while (widget && !widget->is_deleting) widget = lv_obj_get_parent(widget);
    return widget != nullptr;
}

void ui_delete_when_possible(lv_obj_t *widget)
{
    bool waits = false;
    lv_obj_tree_walk(widget, [](lv_obj_t *candidate, void *waits) {
        if (!candidate->is_deleting) return LV_OBJ_TREE_WALK_NEXT;
        *static_cast<bool *>(waits) = true;
        return LV_OBJ_TREE_WALK_END;
    }, &waits);
    if (!waits) return lv_obj_delete(widget);
    lv_obj_add_flag(widget, LV_OBJ_FLAG_HIDDEN);
    lv_obj_delete_async(widget);
}
