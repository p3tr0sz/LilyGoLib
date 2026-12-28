#include "control_guards.h"

#include "board_input.h"
#include "screen_size.h"
#include "scroll_lock.h"

void ui_join_default_group(lv_obj_t *control)
{
    lv_group_t *const group = lv_group_get_default();
    if (group && lv_obj_get_group(control) != group) lv_group_add_obj(group, control);
}

static bool is_with_keys(lv_event_t *event)
{
    const lv_indev_type_t device = ui_device_behind(event);
    return device == LV_INDEV_TYPE_ENCODER || device == LV_INDEV_TYPE_KEYPAD;
}

static bool is_with_finger(lv_event_t *event) { return ui_device_behind(event) == LV_INDEV_TYPE_POINTER; }

static bool is_being_edited(lv_obj_t *control) { return lv_group_get_editing(lv_obj_get_group(control)); }

static void end_editing(lv_obj_t *control)
{
    if (lv_group_t *const group = lv_obj_get_group(control)) lv_group_set_editing(group, false);
}

static void slider_moved(lv_event_t *event, lv_obj_t *slider)
{
    switch (lv_event_get_code(event)) {
        case LV_EVENT_FOCUSED:
            lv_obj_scroll_to_view_recursive(slider, LV_ANIM_ON);
            if (is_with_keys(event)) ui_lock_scroll_around(slider);
            break;
        case LV_EVENT_PRESSED:
        case LV_EVENT_PRESSING:
            /* On the watch a finger that goes up or down scrolls the page, and LVGL then leaves the slider alone. */
            if (ui_is_small_screen() || !is_with_finger(event)) ui_lock_scroll_around(slider);
            break;
        case LV_EVENT_VALUE_CHANGED:
            if (is_being_edited(slider) || is_with_keys(event)) ui_lock_scroll_around(slider);
            break;
        default: break;
    }
}

static void slider_let_go(lv_event_t *event, lv_obj_t *slider)
{
    switch (lv_event_get_code(event)) {
        case LV_EVENT_RELEASED:
        case LV_EVENT_PRESS_LOST:
        case LV_EVENT_CANCEL:
            if (is_with_finger(event)) ui_unlock_scroll();
            break;
        case LV_EVENT_KEY:
            if (lv_event_get_key(event) == LV_KEY_ESC) end_editing(slider);
            break;
        case LV_EVENT_DEFOCUSED:
            end_editing(slider);
            ui_unlock_scroll();
            break;
        case LV_EVENT_DELETE: ui_unlock_scroll(); break;
        default: break;
    }
}

/* LVGL lets the page scroll again whenever the slider changes its size or is let go. */
static void keep_scrolling_local(lv_obj_t *slider)
{
    lv_obj_remove_flag(slider, LV_OBJ_FLAG_SCROLL_CHAIN);
    if (ui_is_small_screen()) return;
    const bool is_wide = lv_obj_get_width(slider) >= lv_obj_get_height(slider);
    lv_obj_add_flag(slider, is_wide ? LV_OBJ_FLAG_SCROLL_CHAIN_VER : LV_OBJ_FLAG_SCROLL_CHAIN_HOR);     /* across it */
}

static void slider_cb(lv_event_t *event)
{
    lv_obj_t *const slider = lv_event_get_target_obj(event);
    slider_moved(event, slider);
    slider_let_go(event, slider);
    keep_scrolling_local(slider);
}

void ui_prepare_slider_for_encoder(lv_obj_t *slider)
{
    if (!slider || !lv_obj_check_type(slider, &lv_slider_class)) return;
    ui_join_default_group(slider);
    lv_obj_remove_flag(slider, LV_OBJ_FLAG_SCROLL_CHAIN);
    if (!ui_is_small_screen()) lv_obj_add_flag(slider, LV_OBJ_FLAG_SCROLL_CHAIN_VER);
    lv_obj_add_flag(slider, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_set_style_margin_hor(slider, ui_is_small_screen() ? 0 : 8, 0);
    lv_obj_remove_event_cb(slider, slider_cb);
    lv_obj_add_event_cb(slider, slider_cb, LV_EVENT_ALL, nullptr);
}

static void dropdown_changed(lv_event_t *event, lv_obj_t *dropdown)
{
    switch (lv_event_get_code(event)) {
        case LV_EVENT_FOCUSED:
            lv_obj_scroll_to_view_recursive(dropdown, LV_ANIM_ON);
            ui_lock_scroll_around(dropdown);
            break;
        case LV_EVENT_PRESSED:
        case LV_EVENT_PRESSING:
        case LV_EVENT_KEY:
        case LV_EVENT_ROTARY: ui_lock_scroll_around(dropdown); break;
        case LV_EVENT_RELEASED:
            if (lv_dropdown_is_open(dropdown)) ui_lock_scroll_around(dropdown);
            else ui_unlock_scroll();
            break;
        case LV_EVENT_READY:
        case LV_EVENT_CANCEL:
        case LV_EVENT_DEFOCUSED:
        case LV_EVENT_LEAVE:
        case LV_EVENT_DELETE: ui_unlock_scroll(); break;
        default: break;
    }
}

static void keep_list_scrolling_local(lv_obj_t *dropdown)
{
    if (lv_obj_t *const list = lv_dropdown_get_list(dropdown)) lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLL_CHAIN);
}

static void dropdown_cb(lv_event_t *event)
{
    lv_obj_t *const dropdown = lv_event_get_target_obj(event);
    dropdown_changed(event, dropdown);
    keep_list_scrolling_local(dropdown);
}

void ui_prepare_dropdown_for_encoder(lv_obj_t *dropdown)
{
    if (!dropdown || !lv_obj_check_type(dropdown, &lv_dropdown_class)) return;
    ui_join_default_group(dropdown);
    lv_obj_add_flag(dropdown, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    keep_list_scrolling_local(dropdown);
    lv_obj_remove_event_cb(dropdown, dropdown_cb);
    lv_obj_add_event_cb(dropdown, dropdown_cb, LV_EVENT_ALL, nullptr);
}
