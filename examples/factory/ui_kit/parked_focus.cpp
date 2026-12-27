#include "parked_focus.h"

#include "page_slide.h"
#include "widget_life.h"

#include <vector>

static bool is_moved_by_keys(lv_group_t *group)
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        const lv_indev_type_t type = lv_indev_get_type(input);
        const bool has_keys = type == LV_INDEV_TYPE_ENCODER || type == LV_INDEV_TYPE_KEYPAD;
        if (has_keys && lv_indev_get_group(input) == group) return true;
    }
    return false;
}

static std::vector<lv_obj_t *> widgets_of(lv_group_t *group)
{
    std::vector<lv_obj_t *> widgets(lv_group_get_obj_count(group));
    for (uint32_t i = 0; i < widgets.size(); i++) widgets[i] = lv_group_get_obj_by_index(group, i);
    return widgets;
}

void ParkedFocus::park()
{
    forget();
    lv_group_t *group = lv_group_get_default();
    if (!group || !is_moved_by_keys(group)) return;
    const std::vector<lv_obj_t *> widgets = widgets_of(group);
    waiting_ = lv_group_create();
    if (!waiting_) return;
    lv_group_focus_freeze(waiting_, true);      /* or the first one would get the focus of this group */
    taken_from_ = group;
    focused_ = lv_group_get_focused(group);
    if (focused_) shown_ = static_cast<lv_state_t>(lv_obj_get_state(focused_) & LV_STATE_FOCUS_KEY);
    lv_group_remove_all_objs(group);            /* tells the focused one, which may delete others */
    for (lv_obj_t *widget : widgets) {
        if (ui_exists(widget)) lv_group_add_obj(waiting_, widget);
    }
}

/* On a page that is neither leaving nor being deleted, nor lies on one that is. */
static bool stays(lv_obj_t *widget)
{
    lv_obj_t *const page = ui_page_of(widget);
    return page && ui_page_to_cover(widget) == page;
}

/* LVGL puts a new widget into the default group, also one that is made on a page below the one that has the focus. */
void ParkedFocus::take_those_that_stay(lv_group_t *group)
{
    if (!waiting_ || !group) return;
    for (uint32_t i = 0; lv_obj_t *widget = lv_group_get_obj_by_index(group, i);) {
        if (stays(widget)) lv_group_add_obj(waiting_, widget);      /* takes it out of the other one */
        else i++;
    }
}

/* May run in a callback of LVGL, so nothing here takes C++ memory. */
void ParkedFocus::give_back()
{
    if (waiting_ && lv_group_get_default()) {
        take_those_that_stay(taken_from_);
        lv_group_remove_all_objs(taken_from_);
        lv_group_set_editing(taken_from_, false);
        lv_group_focus_freeze(taken_from_, true);
        while (lv_obj_t *widget = lv_group_get_obj_by_index(waiting_, 0)) {
            if (ui_is_being_deleted(widget)) lv_group_remove_obj(widget);
            else lv_group_add_obj(taken_from_, widget);
        }
        lv_group_focus_freeze(taken_from_, false);
        focus_again();
    }
    forget();
}

/* The one that had it, or the first when that is gone. */
void ParkedFocus::focus_again()
{
    lv_obj_t *next = lv_group_get_obj_by_index(taken_from_, 0);
    for (uint32_t i = 0; lv_obj_t *widget = lv_group_get_obj_by_index(taken_from_, i); i++) {
        if (widget == focused_) next = widget;
    }
    if (!next) return;
    lv_group_focus_obj(next);
    if (next == focused_ && ui_exists(next)) lv_obj_add_state(next, shown_);
}

void ParkedFocus::forget()
{
    if (waiting_) lv_group_delete(waiting_);
    waiting_ = taken_from_ = nullptr;
    focused_ = nullptr;
    shown_ = LV_STATE_DEFAULT;
}
