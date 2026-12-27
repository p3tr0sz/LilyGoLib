#include "round_button.h"

#include "theme.h"

/* Resolved for each kind when it is made, because the accent follows the theme. */
struct Look {
    lv_style_t *style;
    lv_color_t pressed, ink;
};

static Look look_of(RoundButton kind)
{
    if (kind == RoundButton::Main) return { ui_accent_button_style(), UI_COLOR_ACCENT_DIM, lv_color_black() };
    return { ui_card_style(), UI_COLOR_CARD_FOCUS, UI_COLOR_TEXT_PRIMARY };
}

lv_obj_t *ui_create_round_button(lv_obj_t *parent, int32_t diameter, RoundButton kind, lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *button = lv_obj_create(parent);
    if (!button) return nullptr;
    const Look look = look_of(kind);
    lv_obj_add_style(button, look.style, 0);
    lv_obj_set_size(button, diameter, diameter);
    lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_text_color(button, look.ink, 0);
    lv_obj_set_style_bg_color(button, look.pressed, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(button, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_group_remove_obj(button);
    if (cb) lv_obj_add_event_cb(button, cb, LV_EVENT_CLICKED, user_data);
    return button;
}

/* The state of the button is not passed on by itself. */
static lv_obj_t *put_on(lv_obj_t *button, lv_obj_t *part)
{
    lv_obj_center(part);
    lv_obj_set_state(part, LV_STATE_DISABLED, lv_obj_has_state(button, LV_STATE_DISABLED));
    return part;
}

lv_obj_t *ui_add_button_text(lv_obj_t *button, const char *text, const lv_font_t *font)
{
    lv_obj_t *label = lv_label_create(button);
    if (!label) return nullptr;
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_opa(label, LV_OPA_40, LV_STATE_DISABLED);
    return put_on(button, label);
}

lv_obj_t *ui_add_button_icon(lv_obj_t *button, const lv_image_dsc_t *icon)
{
    lv_obj_t *image = lv_image_create(button);
    if (!image) return nullptr;
    lv_image_set_src(image, icon);
    lv_obj_set_style_image_recolor(image, lv_obj_get_style_text_color(button, LV_PART_MAIN), 0);
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_COVER, 0);
    lv_obj_set_style_image_opa(image, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE);
    return put_on(button, image);
}

void ui_round_button_set_idle(lv_obj_t *button, bool idle)
{
    if (lv_obj_has_state(button, LV_STATE_DISABLED) == idle) return;
    lv_obj_set_state(button, LV_STATE_DISABLED, idle);
    for (uint32_t i = 0; i < lv_obj_get_child_count(button); i++) {
        lv_obj_set_state(lv_obj_get_child(button, i), LV_STATE_DISABLED, idle);
    }
}
