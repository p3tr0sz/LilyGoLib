#include "parked_focus.h"

#include "page_slide.h"
#include "widget_life.h"

#include <lvgl_private.h>

#include <utility>

/* While a message is open they are with that. */
static bool are_there_keys()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        const lv_indev_type_t type = lv_indev_get_type(input);
        const bool has_keys = type == LV_INDEV_TYPE_ENCODER || type == LV_INDEV_TYPE_KEYPAD;
        if (has_keys && lv_indev_get_group(input)) return true;
    }
    return false;
}

/* Nobody has the focus after it, as before a widget is moved: LVGL tells the one that has it in the middle of
 * lv_group_remove_all_objs(), and crashes when that deletes itself. Here it may. It cannot take the focus again, but when
 * it closes its page, a widget below gets it: call this until nobody has it. */
static void take_focus(lv_group_t *group)
{
    lv_obj_t *const focused = *std::exchange(group->obj_focus, nullptr);
    const bool was_frozen = group->frozen;
    lv_group_focus_freeze(group, true);
    lv_obj_send_event(focused, LV_EVENT_DEFOCUSED, lv_indev_active());
    lv_group_focus_freeze(group, was_frozen);
}

void ParkedFocus::park()
{
    forget();
    lv_group_t *group = lv_group_get_default();
    if (!group || !are_there_keys()) return;
    waiting_ = lv_group_create();
    if (!waiting_) return;
    lv_group_focus_freeze(waiting_, true);      /* or the first one would get the focus of this group */
    taken_from_ = group;
    while (lv_obj_t *widget = lv_group_get_focused(group)) {
        focused_ = widget;
        shown_ = static_cast<lv_state_t>(lv_obj_get_state(widget) & LV_STATE_FOCUS_KEY);
        take_focus(group);
    }
    while (lv_obj_t *widget = lv_group_get_obj_by_index(group, 0)) lv_group_add_obj(waiting_, widget);
}

/* On a page that is neither leaving nor being deleted, nor lies on one that is. */
static bool stays(lv_obj_t *widget)
{
    lv_obj_t *const page = ui_page_of(widget);
    return page && ui_page_to_cover(widget) == page;
}

/* Its page may have been closed when the focus was taken from the one above. A widget on no page only goes by itself. */
static bool goes(lv_obj_t *widget)
{
    return ui_is_being_deleted(widget) || (ui_page_of(widget) && !stays(widget));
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
        while (lv_group_get_focused(taken_from_)) take_focus(taken_from_);
        take_those_that_stay(taken_from_);
        lv_group_remove_all_objs(taken_from_);
        lv_group_set_editing(taken_from_, false);
        lv_group_focus_freeze(taken_from_, true);
        while (lv_obj_t *widget = lv_group_get_obj_by_index(waiting_, 0)) {
            if (goes(widget)) lv_group_remove_obj(widget);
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
