#include "usb_disk_overlay.h"

#include "lit_while_shown.h"
#include "ui_kit/theme.h"

static lv_obj_t *add_line(lv_obj_t *overlay, const char *text, lv_color_t color, const lv_font_t *font)
{
    lv_obj_t *line = lv_label_create(overlay);
    lv_label_set_text(line, text);
    lv_obj_set_style_text_color(line, color, 0);
    lv_obj_set_style_text_font(line, font, 0);
    return line;
}

lv_obj_t *create_usb_disk_overlay(const char *storage)
{
    lv_obj_t *overlay = lv_obj_create(lv_screen_active());
    keep_display_lit_while_shown(overlay);
    lv_obj_set_size(overlay, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(overlay, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(overlay, 0, 0);
    lv_obj_set_style_radius(overlay, 0, 0);
    lv_obj_set_style_pad_all(overlay, 16, 0);
    lv_obj_remove_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(overlay, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(overlay, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    add_line(overlay, LV_SYMBOL_USB, UI_COLOR_ACCENT, &lv_font_montserrat_28);
    add_line(overlay, "USB Disk Mode", UI_COLOR_TEXT_PRIMARY, &lv_font_montserrat_20);
    lv_label_set_text_fmt(add_line(overlay, "", UI_COLOR_TEXT_SECONDARY, &lv_font_montserrat_14), "%s exposed", storage);
    lv_obj_t *hint = add_line(overlay, "Please wait for the disk to appear on your computer.\nEject from computer to return.",
                              UI_COLOR_WARNING, &lv_font_montserrat_12);
    lv_obj_set_width(hint, LV_PCT(90));
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    return overlay;
}
