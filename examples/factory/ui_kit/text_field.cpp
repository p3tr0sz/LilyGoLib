#include "text_field.h"

#include "board_input.h"
#include "control_guards.h"
#include "keyboard.h"
#include "theme.h"
#include "widget_life.h"

static lv_obj_t *s_field = nullptr;         /* the one that somebody types into */

static void begin(lv_obj_t *field)
{
    s_field = field;
    enable_keyboard();
}

static void end(lv_obj_t *field)
{
    if (ui_exists(field)) {
        if (lv_group_t *const group = lv_obj_get_group(field)) lv_group_set_editing(group, false);
    }
    if (s_field == field) s_field = nullptr;
    disable_keyboard();
}

static bool is_typed_into(lv_obj_t *field) { return lv_obj_has_state(field, LV_STATE_EDITED); }

static void clicked(lv_event_t *event, lv_obj_t *field)
{
    const lv_indev_type_t device = ui_device_behind(event);
    const bool is_with_keys = device == LV_INDEV_TYPE_ENCODER || device == LV_INDEV_TYPE_KEYPAD;
    if (is_with_keys && is_typed_into(field)) end(field);
    else if (device == LV_INDEV_TYPE_POINTER) begin(field);
}

static void state_changed(lv_obj_t *field)
{
    if (lv_obj_has_state(field, LV_STATE_FOCUSED) && is_typed_into(field)) begin(field);
    else if (s_field == field && !is_typed_into(field)) end(field);
}

static void key_pressed(lv_event_t *event, lv_obj_t *field)
{
    if (lv_event_get_key(event) != LV_KEY_ESC) return;
    end(field);
    lv_event_stop_processing(event);
}

static void deleted(lv_obj_t *field)
{
    if (s_field != field) return;
    s_field = nullptr;
    disable_keyboard();
}

static void field_cb(lv_event_t *event)
{
    lv_obj_t *const field = lv_event_get_target_obj(event);
    switch (lv_event_get_code(event)) {
        case LV_EVENT_FOCUSED:
            lv_obj_scroll_to_view_recursive(field, LV_ANIM_ON);
            if (is_typed_into(field)) begin(field);
            break;
        case LV_EVENT_CLICKED: clicked(event, field); break;
        case LV_EVENT_STATE_CHANGED: state_changed(field); break;
        case LV_EVENT_KEY: key_pressed(event, field); break;
        case LV_EVENT_READY:
        case LV_EVENT_CANCEL:
        case LV_EVENT_DEFOCUSED:
        case LV_EVENT_LEAVE: end(field); break;
        case LV_EVENT_DELETE: deleted(field); break;
        default: break;
    }
    lv_obj_remove_flag(field, LV_OBJ_FLAG_SCROLL_CHAIN);
}

static bool is_field(lv_obj_t *widget) { return widget && lv_obj_check_type(widget, &lv_textarea_class); }

void ui_style_textarea(lv_obj_t *textarea)
{
    if (!is_field(textarea)) return;
    lv_textarea_set_text_selection(textarea, false);
    lv_textarea_set_cursor_click_pos(textarea, false);
    lv_obj_set_scrollbar_mode(textarea, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(textarea, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_set_style_bg_color(textarea, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(textarea, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(textarea, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_border_color(textarea, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_border_color(textarea, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(textarea, 1, 0);
    lv_obj_set_style_radius(textarea, 7, 0);
    lv_obj_set_style_bg_color(textarea, UI_COLOR_TEXT_PRIMARY, LV_PART_CURSOR);
    lv_obj_set_style_bg_opa(textarea, LV_OPA_TRANSP, LV_PART_CURSOR);
    lv_obj_set_style_bg_opa(textarea, LV_OPA_COVER,
                            static_cast<lv_style_selector_t>(LV_PART_CURSOR) | static_cast<lv_style_selector_t>(LV_STATE_EDITED));
}

void ui_prepare_textarea_for_encoder(lv_obj_t *textarea)
{
    if (!is_field(textarea)) return;
    ui_style_textarea(textarea);
    ui_join_default_group(textarea);
    lv_obj_add_flag(textarea, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_remove_event_cb(textarea, field_cb);
    lv_obj_add_event_cb(textarea, field_cb, LV_EVENT_ALL, nullptr);
}
