/* The rows of a card that come with their control: a switch, a slider, a dropdown or a button. */
#include "card_sizes.h"
#include "cards.h"
#include "feedback.h"
#include "pills.h"
#include "screen_size.h"
#include "slider_row.h"
#include "styles.h"
#include "tappable_row.h"
#include "theme.h"

/* Where the control is made: ui_create_card_item() puts it into the row and deletes this. */
static lv_obj_t *box_for_now(lv_obj_t *card) { return lv_obj_create(card); }

static void listen(lv_obj_t *control, lv_event_cb_t callback, lv_event_code_t code)
{
    if (callback) lv_obj_add_event_cb(control, callback, code, nullptr);
}

lv_obj_t *ui_create_card_slider(lv_obj_t *card, const char *icon, const char *title, int32_t min, int32_t max, int32_t val,
                                lv_event_cb_t cb)
{
    if (!ui_is_small_screen()) return ui_create_card_level(card, icon, title, min, max, val, cb);
    lv_obj_t *const slider = lv_slider_create(box_for_now(card));
    lv_obj_set_height(slider, 12);
    lv_slider_set_range(slider, min, max);
    lv_slider_set_value(slider, val, LV_ANIM_OFF);
    lv_obj_set_flex_grow(slider, 1);                /* so that no space is left before it */
    listen(slider, cb, LV_EVENT_VALUE_CHANGED);
    return ui_create_card_item(card, icon, title, slider);
}

static void turn_over_cb(lv_event_t *event)
{
    lv_obj_t *const control = static_cast<lv_obj_t *>(lv_event_get_user_data(event));
    if (lv_obj_has_state(control, LV_STATE_DISABLED)) return;
    lv_obj_set_state(control, LV_STATE_CHECKED, !lv_obj_has_state(control, LV_STATE_CHECKED));
    ui_feedback(Feedback::Tap);
    lv_obj_send_event(control, LV_EVENT_VALUE_CHANGED, nullptr);
}

lv_obj_t *ui_create_card_switch(lv_obj_t *card, const char *icon, const char *title, bool checked, lv_event_cb_t cb)
{
    lv_obj_t *const control = lv_switch_create(box_for_now(card));
    lv_obj_set_size(control, ui_card_sizes().switch_width, ui_card_sizes().switch_height);
    if (checked) lv_obj_add_state(control, LV_STATE_CHECKED);
    listen(control, cb, LV_EVENT_VALUE_CHANGED);
    if (ui_is_small_screen()) return ui_create_card_item(card, icon, title, control);
    /* A finger may tap anywhere on the row. */
    lv_obj_remove_flag(control, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *const row = ui_create_card_item(card, icon, title, control);
    ui_make_row_tappable(row, turn_over_cb, control);
    return row;
}

lv_obj_t *ui_create_card_dropdown(lv_obj_t *card, const char *icon, const char *title, const char *options, uint8_t sel,
                                  lv_event_cb_t cb)
{
    lv_obj_t *const dropdown = lv_dropdown_create(box_for_now(card));
    lv_dropdown_set_options(dropdown, options);
    lv_dropdown_set_selected(dropdown, sel);
    if (ui_is_small_screen()) lv_obj_set_height(dropdown, 32);
    listen(dropdown, cb, LV_EVENT_VALUE_CHANGED);
    return ui_create_card_item(card, icon, title, dropdown);
}

lv_obj_t *ui_create_card_picker(lv_obj_t *card, const char *icon, const char *title, const char *options, uint8_t sel,
                                lv_event_cb_t cb)
{
    return ui_create_card_dropdown(card, icon, title, options, sel, cb);
}

static lv_obj_t *make_small_button(lv_obj_t *parent, const char *text)
{
    lv_obj_t *const button = lv_button_create(parent);
    lv_obj_set_size(button, LV_SIZE_CONTENT, 32);
    lv_obj_set_style_bg_color(button, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_border_width(button, 0, 0);
    ui_add_accent_focus_style(button);
    lv_obj_t *const label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return button;
}

/* On the watch one verb on a pill: the title only named the button. */
lv_obj_t *ui_create_card_button(lv_obj_t *card, const char *icon, const char *title, const char *btn_text, lv_event_cb_t cb)
{
    if (!ui_is_small_screen()) {
        return lv_obj_get_parent(ui_create_action_pill(card, btn_text ? btn_text : "", cb, nullptr));
    }
    lv_obj_t *const button = make_small_button(box_for_now(card), btn_text);
    listen(button, cb, LV_EVENT_CLICKED);
    return ui_create_card_item(card, icon, title, button);
}
