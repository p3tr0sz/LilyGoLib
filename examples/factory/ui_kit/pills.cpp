#include "pills.h"

#include "card_dividers.h"
#include "cards.h"
#include "fonts.h"
#include "theme.h"

static constexpr int32_t PILL_HEIGHT = 82;

static void style_pill(lv_obj_t *button)
{
    lv_obj_add_style(button, ui_accent_button_style(), 0);
    lv_obj_set_size(button, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(button, PILL_HEIGHT, 0);        /* a second line makes it higher */
    lv_obj_set_flex_grow(button, 1);
    lv_obj_set_style_radius(button, PILL_HEIGHT / 2, 0);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_pad_hor(button, 24, 0);
    lv_obj_set_style_pad_ver(button, 0, 0);
    /* Dark text reads on every accent, including Mono's white. */
    lv_obj_set_style_text_color(button, lv_color_black(), 0);
    lv_obj_set_style_text_color(button, lv_color_black(), LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(button, UI_COLOR_ACCENT_DIM, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_FOCUS, LV_STATE_DISABLED);
    lv_obj_set_style_text_color(button, UI_COLOR_TEXT_SECONDARY, LV_STATE_DISABLED);
}

static void add_label(lv_obj_t *button, const char *text, const lv_font_t *font)
{
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_ver(label, 4, 0);
    lv_obj_center(label);
}

static lv_obj_t *add_pill(lv_obj_t *card, const char *text, const lv_font_t *font, lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *button = lv_button_create(card);
    if (!button) return nullptr;
    style_pill(button);
    add_label(button, text, font);
    if (cb) lv_obj_add_event_cb(button, cb, LV_EVENT_CLICKED, user_data);
    lv_obj_t *row = ui_create_card_item(card, nullptr, nullptr, button);
    if (!row) return nullptr;
    lv_group_remove_obj(button);        /* a focused pill would keep the theme's focus ring after a tap */
    ui_card_row_without_divider(row);   /* pills sit between other rows; a line under them is noise */
    return button;
}

lv_obj_t *ui_create_action_pill(lv_obj_t *card, const char *verb, lv_event_cb_t cb, void *user_data)
{
    return add_pill(card, verb, ui_body_font(), cb, user_data);
}

lv_obj_t *ui_create_icon_pill(lv_obj_t *card, const char *symbol, lv_event_cb_t cb, void *user_data)
{
    return add_pill(card, symbol, ui_symbol_font(), cb, user_data);
}
