#include "action_button.h"

#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"

namespace power {

namespace {

constexpr int32_t HEIGHT = 72, PADDING = 9;

lv_obj_t *create_button(lv_obj_t *parent)
{
    lv_obj_t *const button = ui_made(lv_button_create(parent));
    lv_obj_set_size(button, LV_PCT(100), HEIGHT);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_pad_all(button, PADDING, 0);
    lv_obj_set_style_pad_column(button, PADDING, 0);
    lv_obj_set_flex_flow(button, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(button, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(button, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    ui_add_accent_focus_style(button);
    return button;
}

lv_obj_t *add_label(lv_obj_t *parent, const char *text, const lv_font_t *font)
{
    lv_obj_t *const label = ui_made(lv_label_create(parent));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    return label;
}

lv_obj_t *add_column(lv_obj_t *button)
{
    lv_obj_t *const column = ui_made(lv_obj_create(button));
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, 1, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(column, 1);
    lv_obj_set_style_pad_row(column, 2, 0);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(column, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(column, LV_OBJ_FLAG_CLICKABLE);      /* the whole button is held */
    return column;
}

/* The second line. */
lv_obj_t *add_texts(lv_obj_t *button, const ActionTexts &texts)
{
    lv_obj_t *const column = add_column(button);
    lv_obj_t *const title = add_label(column, texts.title, ui_message_font());
    lv_obj_set_width(title, LV_PCT(100));
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_t *const detail = add_label(column, texts.detail, ui_caption_font());
    lv_label_set_long_mode(detail, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(detail, LV_PCT(100));
    return detail;
}

}   // namespace

ActionButton create_main_button(lv_obj_t *parent, const ActionTexts &texts, lv_color_t color)
{
    lv_obj_t *const button = create_button(parent);
    lv_obj_set_style_bg_color(button, color, 0);
    lv_obj_set_style_bg_color(button, lv_color_darken(color, LV_OPA_20), LV_STATE_PRESSED);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_set_style_text_color(add_label(button, texts.icon, &lv_font_montserrat_22), lv_color_white(), 0);
    lv_obj_t *const detail = add_texts(button, texts);
    lv_obj_set_style_text_color(detail, lv_color_hex(0xF4F4F4), 0);
    add_label(button, LV_SYMBOL_RIGHT, ui_message_font());
    return { button, detail };
}

ActionButton create_other_button(lv_obj_t *parent, const ActionTexts &texts, lv_color_t icon_color)
{
    lv_obj_t *const button = create_button(parent);
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_border_color(button, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_text_color(add_label(button, texts.icon, &lv_font_montserrat_22), icon_color, 0);
    lv_obj_t *const detail = add_texts(button, texts);
    lv_obj_set_style_text_color(detail, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_color(add_label(button, LV_SYMBOL_RIGHT, ui_message_font()), UI_COLOR_TEXT_SECONDARY, 0);
    return { button, detail };
}

}   // namespace power
