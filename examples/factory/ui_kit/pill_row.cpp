#include "pill_row.h"

#include "fonts.h"
#include "theme.h"

lv_obj_t *ui_create_pill_row(lv_obj_t *parent)
{
    lv_obj_t *const row = lv_obj_create(parent);
    lv_obj_add_style(row, ui_card_style(), 0);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_radius(row, UI_PILL_ROW_HEIGHT / 2, 0);
    lv_obj_set_style_pad_hor(row, (UI_PILL_ROW_HEIGHT - UI_PILL_ROW_DISC) / 2, 0);
    lv_obj_set_style_pad_ver(row, (UI_PILL_ROW_HEIGHT - UI_PILL_ROW_DISC) / 2, 0);
    lv_obj_set_style_pad_column(row, 16, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

lv_obj_t *ui_add_pill_row_text(lv_obj_t *row, const char *text)
{
    lv_obj_t *const label = lv_label_create(row);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, ui_body_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_pad_ver(label, LV_MAX((UI_PILL_ROW_DISC - lv_font_get_line_height(ui_body_font())) / 2, 0), 0);      /* one line is as high as a disc */
    lv_obj_set_flex_grow(label, 1);
    return label;
}
