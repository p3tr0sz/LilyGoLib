#include "message_look.h"

#include "fonts.h"
#include "screen_size.h"
#include "theme.h"

static void make_card(lv_obj_t *box)
{
    lv_obj_set_size(box, LV_PCT(94), LV_PCT(78));       /* room for a few lines on a small display */
    lv_obj_set_style_bg_color(box, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(box, 20, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_border_color(box, UI_COLOR_DIVIDER, 0);
}

static void make_transparent(lv_obj_t *part)
{
    lv_obj_set_style_bg_opa(part, LV_OPA_TRANSP, 0);
    lv_obj_set_height(part, LV_SIZE_CONTENT);
}

static void fill_screen(lv_obj_t *box, lv_obj_t *title, lv_obj_t *text)
{
    lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_radius(box, 0, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_bg_color(box, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(box, 40, 0);
    lv_obj_set_style_pad_ver(box, 20, 0);

    make_transparent(lv_msgbox_get_header(box));
    lv_obj_set_flex_grow(title, 1);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_align(text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_flex_align(lv_msgbox_get_content(box), LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
}

/* As ui_create_card_action(): dark on the accent reads in every theme. */
static void make_pill(lv_obj_t *button)
{
    lv_obj_set_size(button, LV_PCT(100), 82);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(button, lv_color_black(), 0);
    lv_obj_set_style_text_color(button, lv_color_black(), LV_STATE_PRESSED);
}

static void make_plain(lv_obj_t *button, lv_color_t color)
{
    lv_obj_set_size(button, LV_PCT(100), 64);
    lv_obj_set_style_bg_opa(button, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(button, color, 0);
    lv_obj_set_style_text_color(button, color, LV_STATE_PRESSED);
}

static void round_button(lv_obj_t *button)
{
    lv_obj_set_flex_grow(button, 0);
    lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_bg_color(button, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_bg_color(button, UI_COLOR_ACCENT_DIM, LV_STATE_PRESSED);
    lv_obj_set_style_text_font(button, ui_body_font(), 0);
}

/* One below the other, or from the last one on. */
static void stack_buttons(lv_obj_t *footer, MessageStyle style)
{
    const bool is_against = style == MessageStyle::AdvisesAgainst;
    make_transparent(footer);
    lv_obj_set_flex_flow(footer, is_against ? LV_FLEX_FLOW_COLUMN_REVERSE : LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(footer, 8, 0);
    const uint32_t count = lv_obj_get_child_count(footer);
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *const button = lv_obj_get_child(footer, static_cast<int32_t>(i));
        const bool changes_nothing = count > 1 && i == count - 1;
        round_button(button);
        if (changes_nothing == is_against) make_pill(button);
        else make_plain(button, is_against ? UI_COLOR_DANGER : UI_COLOR_TEXT_PRIMARY);
    }
}

void ui_style_message(lv_obj_t *box, lv_obj_t *title, lv_obj_t *text, MessageStyle style)
{
    lv_label_set_long_mode(text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(text, LV_PCT(100));
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_color(text, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, ui_message_title_font(), 0);
    lv_obj_set_style_text_font(text, ui_message_font(), 0);
    if (ui_is_small_screen()) return make_card(box);
    fill_screen(box, title, text);
    stack_buttons(lv_msgbox_get_footer(box), style);
}
