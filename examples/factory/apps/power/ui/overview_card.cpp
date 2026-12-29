#include "overview_card.h"

#include "power_words.h"
#include "ui_kit/fonts.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"

namespace power {

namespace {

lv_obj_t *add_label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *const label = ui_made(lv_label_create(parent));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

lv_obj_t *create_card(lv_obj_t *root, lv_color_t border)
{
    lv_obj_t *const card = ui_made(lv_obj_create(root));
    lv_obj_set_size(card, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x111418), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, border, 0);
    lv_obj_set_style_border_opa(card, LV_OPA_50, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 11, 0);
    lv_obj_set_style_pad_row(card, 5, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    ui_add_accent_focus_style(card);
    /* It does nothing, but with an encoder the page only scrolls to what can have the focus. */
    if (ui_are_there_keys()) lv_group_add_obj(lv_group_get_default(), card);
    return card;
}

}   // namespace

lv_color_t color_of(PowerOffKind kind)
{
    switch (kind) {
    case PowerOffKind::Shutdown: break;
    case PowerOffKind::ShipMode: return lv_color_hex(0xFFB020);
    case PowerOffKind::DeepSleep: return lv_color_hex(0x2B7DE9);
    }
    return lv_color_hex(0xE05252);
}

void OverviewCard::build(lv_obj_t *root, const char *chip_name)
{
    lv_obj_t *const card = create_card(root, color_of(kind_));
    add_texts(card);
    add_last_line(card, chip_name);
}

void OverviewCard::add_texts(lv_obj_t *card)
{
    const Explanation words = explanation(kind_);
    add_label(card, words.kind_of_end, ui_caption_font(), color_of(kind_));
    lv_obj_t *const title = add_label(card, "", ui_message_title_font(), UI_COLOR_TEXT_PRIMARY);
    lv_label_set_text_fmt(title, LV_SYMBOL_POWER "  %s", words.title);
    lv_obj_set_width(title, LV_PCT(100));
    ui_made(ui_create_note(card, words.text));
}

/* The name of the chip on the left, the status on the right. */
void OverviewCard::add_last_line(lv_obj_t *card, const char *chip_name)
{
    lv_obj_t *const line = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(line);
    lv_obj_set_size(line, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(line, 3, 0);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    lv_label_set_text_fmt(ui_made(ui_create_caption(line, "")), "CTRL  %s", chip_name);
    status_ = ui_made(ui_create_caption(line, ""));
}

void OverviewCard::show(bool can_shut_down)
{
    if (kind_ == PowerOffKind::DeepSleep) {
        ui_label_set_text_if_changed(status_, LV_SYMBOL_PAUSE " SLEEP POWER-OFF");
        lv_obj_set_style_text_color(status_, color_of(kind_), 0);
        return;
    }
    ui_label_set_text_if_changed(status_, can_shut_down ? LV_SYMBOL_OK " READY" : LV_SYMBOL_USB " USB-C CONNECTED");
    lv_obj_set_style_text_color(status_, can_shut_down ? UI_COLOR_ACCENT : UI_COLOR_WARNING, 0);
}

}   // namespace power
