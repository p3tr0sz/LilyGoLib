/**
 * @file      ui_signal_row.cpp
 * @license   MIT
 *
 * A card row with two lines and a value (ui_kit/cards.h), in each board's own sizes.
 */
#include "ui_define.h"

lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title,
                                    const char *detail, const char *value, lv_color_t color,
                                    lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *row = ui_create_card_item(card, icon, NULL, NULL);
    if (icon) lv_obj_set_style_text_color(lv_obj_get_child(row, 0), color, 0);

    lv_obj_t *col = lv_obj_create(row);
    lv_obj_remove_style_all(col);
    lv_obj_set_size(col, 1, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 2, 0);
    lv_obj_remove_flag(col, LV_OBJ_FLAG_CLICKABLE);   /* Taps go to the row */
    lv_obj_remove_flag(col, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *name = lv_label_create(col);
    lv_label_set_text(name, title ? title : "");
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
    /* One line each: a fixed height makes LVGL end a long name in dots. */
    const int32_t name_h = lv_font_get_line_height(lv_obj_get_style_text_font(row, LV_PART_MAIN));
    lv_obj_set_size(name, LV_PCT(100), name_h);
    lv_obj_set_style_text_color(name, UI_COLOR_TEXT_PRIMARY, 0);

    if (detail && detail[0]) {
        lv_obj_t *sub = lv_label_create(col);
        lv_label_set_text(sub, detail);
        lv_label_set_long_mode(sub, LV_LABEL_LONG_DOT);
        lv_obj_set_size(sub, LV_PCT(100), lv_font_get_line_height(UI_FONT_CAPTION));
        lv_obj_set_style_text_font(sub, UI_FONT_CAPTION, 0);
        lv_obj_set_style_text_color(sub, UI_COLOR_TEXT_SECONDARY, 0);
    }

    if (value) {
        lv_obj_t *val = lv_label_create(row);
        lv_label_set_text(val, value);
        lv_obj_set_style_text_color(val, color, 0);
    }

    /* Two lines in the row's usual height. */
    int32_t content_h = name_h;
    if (detail && detail[0]) content_h += 2 + lv_font_get_line_height(UI_FONT_CAPTION);
    int32_t pad = LV_MAX(8, (UI_ROW_MIN_H - content_h) / 2);
    lv_obj_set_style_pad_ver(row, pad, 0);

    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    if (cb) lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, user_data);
    return row;
}
