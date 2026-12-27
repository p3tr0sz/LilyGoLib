/* LVGL reports to a widget when it loses the focus, the finger or a scroll. Deleting a page causes such
 * reports, so everything that could is ended here first. After this a widget of the page only hears
 * LV_EVENT_DELETE: ui_kit/tests/lvgl and shell/tests/lvgl check that with both versions of LVGL in use. */
#include "lifted_widget.h"
#include "page.h"
#include "page_slide.h"

#include <lvgl.h>

/* The focused widget goes last: taking it out earlier would focus the next one. */
static void empty_group(lv_group_t *group)
{
    while (const uint32_t count = lv_group_get_obj_count(group)) {
        lv_obj_t *widget = lv_group_get_obj_by_index(group, 0);
        if (count > 1 && widget == lv_group_get_focused(group)) widget = lv_group_get_obj_by_index(group, 1);
        lv_group_remove_obj(widget);
    }
    lv_group_set_editing(group, false);
}

/* On the page, or lifted from it. */
static lv_obj_t *widget_in_a_group(lv_obj_t *page)
{
    lv_obj_t *found = nullptr;
    const lv_obj_tree_walk_cb_t find = [](lv_obj_t *widget, void *result) {
        if (!lv_obj_get_group(widget)) return LV_OBJ_TREE_WALK_NEXT;
        *static_cast<lv_obj_t **>(result) = widget;
        return LV_OBJ_TREE_WALK_END;
    };
    lv_obj_tree_walk(page, find, &found);
    for (uint32_t i = 0; !found && i < lv_obj_get_child_count(lv_layer_top()); i++) {
        lv_obj_t *widget = lv_obj_get_child(lv_layer_top(), i);
        if (ui_is_lifted(widget)) lv_obj_tree_walk(widget, find, &found);
    }
    return found;
}

/* A finger still down does nothing more until it is lifted, as when LVGL deletes the widget below it. */
static void let_go_of_fingers()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        const lv_indev_type_t type = lv_indev_get_type(input);
        if (type != LV_INDEV_TYPE_POINTER && type != LV_INDEV_TYPE_BUTTON) continue;
        if (lv_indev_get_state(input) != LV_INDEV_STATE_RELEASED) lv_indev_wait_release(input);
        lv_indev_reset(input, nullptr);
    }
}

void ui_release_app_page(lv_obj_t *content)
{
    ui_mark_app_closing(lv_obj_get_parent(content));
    /* A callback may make new widgets. Without a default group they do not take the focus again. */
    while (lv_group_t *group = lv_group_get_default()) {
        lv_group_set_default(nullptr);
        empty_group(group);
    }
    /* The default group is another one while a message of the shell is open. */
    while (lv_obj_t *widget = widget_in_a_group(lv_obj_get_parent(content))) {
        empty_group(lv_obj_get_group(widget));
    }
    let_go_of_fingers();
    lv_obj_send_event(lv_obj_get_parent(content), ui_app_closing_event(), nullptr);
}
