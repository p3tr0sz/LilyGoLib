/* LVGL reports to a widget when it loses the focus, the finger or a scroll. Deleting a page causes such
 * reports, so everything that could is ended here first. After this a widget of the page only hears
 * LV_EVENT_DELETE: ui_kit/tests/lvgl and shell/tests/lvgl check that with both versions of LVGL in use. */
#include "page.h"

#include <lvgl_private.h>       /* which widget a finger is on, and whether a widget was drawn */

/* With each of those reports the widget changes its state. For one that was drawn LVGL animates the change,
 * and when it gets no memory for that, the firmware ends. There may be none: the app may go for that very
 * reason, and it gives its memory back only after this. Deleting the page later can need memory as well, for
 * the finger or focus of whatever LVGL turns to next. That is LVGL's own and nothing here prevents it. */
static void change_states_without_animation(lv_obj_t *page)
{
    lv_obj_tree_walk(page, [](lv_obj_t *widget, void *) {
        widget->rendered = false;
        if (lv_obj_check_type(widget, &lv_dropdown_class)) lv_dropdown_get_list(widget)->rendered = false;
        return LV_OBJ_TREE_WALK_NEXT;
    }, nullptr);
}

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

static lv_obj_t *widget_in_a_group(lv_obj_t *page)
{
    lv_obj_t *found = nullptr;
    lv_obj_tree_walk(page, [](lv_obj_t *widget, void *result) {
        if (!lv_obj_get_group(widget)) return LV_OBJ_TREE_WALK_NEXT;
        *static_cast<lv_obj_t **>(result) = widget;
        return LV_OBJ_TREE_WALK_END;
    }, &found);
    return found;
}

/* The list of a dropdown is a child of the screen. */
static bool is_on_page(lv_obj_t *page, lv_obj_t *widget)
{
    while (widget && widget != page) {
        const bool is_list = lv_obj_check_type(widget, &lv_dropdownlist_class);
        widget = is_list ? reinterpret_cast<lv_dropdown_list_t *>(widget)->dropdown : lv_obj_get_parent(widget);
    }
    return widget;
}

/* A finger still down does nothing more until it is lifted, as when LVGL deletes the widget below it. One that
 * is on something else goes on: on the launcher, or on a message of the shell. */
static void let_go_of_fingers(lv_obj_t *page)
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        const lv_indev_type_t type = lv_indev_get_type(input);
        if (type != LV_INDEV_TYPE_POINTER && type != LV_INDEV_TYPE_BUTTON) continue;
        if (!is_on_page(page, input->pointer.act_obj) && !is_on_page(page, input->pointer.scroll_obj)) continue;
        if (lv_indev_get_state(input) != LV_INDEV_STATE_RELEASED) lv_indev_wait_release(input);
        lv_indev_reset(input, nullptr);
    }
}

void ui_release_app_page(lv_obj_t *content)
{
    lv_obj_t *page = lv_obj_get_parent(content);
    change_states_without_animation(page);
    /* A callback may make new widgets. Without a default group they do not take the focus again. */
    lv_group_set_default(nullptr);
    while (lv_obj_t *widget = widget_in_a_group(page)) {
        empty_group(lv_obj_get_group(widget));
        lv_group_set_default(nullptr);          /* a callback may have set one */
    }
    let_go_of_fingers(page);
}
