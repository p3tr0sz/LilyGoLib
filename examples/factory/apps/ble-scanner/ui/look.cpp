#include "look.h"

#include "ui_kit/fonts.h"
#include "ui_kit/theme.h"

#include <string.h>

namespace ble_scanner {

lv_color_t color_of(SignalStrength strength)
{
    switch (strength) {
    case SignalStrength::Strong:   return lv_color_hex(0x00D4AA);
    case SignalStrength::Good:     return lv_color_hex(0xFFB800);
    case SignalStrength::Weak:     return lv_color_hex(0xFF6B35);
    case SignalStrength::VeryWeak: break;
    }
    return lv_color_hex(0x777777);
}

lv_color_t color_of(Tone tone)
{
    switch (tone) {
    case Tone::Good:    return UI_COLOR_ACCENT;
    case Tone::Warning: return UI_COLOR_WARNING;
    case Tone::Error:   return lv_color_hex(0xFF4444);
    case Tone::Quiet:   break;
    }
    return UI_COLOR_TEXT_SECONDARY;
}

lv_obj_t *create_caption(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    if (!label) return nullptr;
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    return label;
}

lv_obj_t *create_note(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = create_caption(parent, text);
    if (!label) return nullptr;
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    return label;
}

void show_text(lv_obj_t *label, const char *text)
{
    if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

bool is_small_screen()
{
    return lv_display_get_horizontal_resolution(nullptr) <= 240 || lv_display_get_vertical_resolution(nullptr) <= 240;
}

}   // namespace ble_scanner
