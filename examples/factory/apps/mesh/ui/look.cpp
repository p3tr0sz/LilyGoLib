#include "look.h"

#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace mesh {

lv_color_t color_of(Delivery delivery)
{
    switch (delivery) {
    case Delivery::Heard:
    case Delivery::HeardAlone:
    case Delivery::PassedOn: return UI_COLOR_ACCENT;
    case Delivery::NotSent: return UI_COLOR_ERROR;
    case Delivery::Waiting:
    case Delivery::Sent: break;
    }
    return UI_COLOR_TEXT_SECONDARY;
}

lv_color_t color_of(const Node &node)
{
    if (node.is_ignored) return UI_COLOR_TEXT_SECONDARY;
    switch (reception_of(node)) {
    case Reception::Good: return lv_color_hex(0x00D4AA);
    case Reception::Fair: return lv_color_hex(0xFFB800);
    case Reception::Weak: break;
    }
    return lv_color_hex(0xFF6B35);
}

const char *icon_of(const Message &message)
{
    return is_heard(message.delivery) ? LV_SYMBOL_ENVELOPE : LV_SYMBOL_UPLOAD;
}

lv_obj_t *create_whole_text(lv_obj_t *card, const char *text)
{
    lv_obj_t *const label = ui_made(lv_label_create(card));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, ui_body_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    return label;
}

lv_obj_t *create_switch(lv_obj_t *card, const char *icon, const char *title, bool is_on)
{
    return ui_row_control(ui_made(ui_create_card_switch(card, icon, title, is_on, nullptr)));
}

}   // namespace mesh
