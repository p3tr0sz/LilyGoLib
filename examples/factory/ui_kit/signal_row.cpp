/* A row of a card with two lines and a value, for something that was found (cards.h). */
#include "card_sizes.h"
#include "cards.h"
#include "fonts.h"
#include "tappable_row.h"
#include "theme.h"

static constexpr int32_t LINE_GAP = 2;

static lv_obj_t *add_lines(lv_obj_t *row)
{
    lv_obj_t *const lines = lv_obj_create(row);
    lv_obj_remove_style_all(lines);
    lv_obj_set_size(lines, 1, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(lines, 1);
    lv_obj_set_flex_flow(lines, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(lines, LINE_GAP, 0);
    lv_obj_remove_flag(lines, LV_OBJ_FLAG_CLICKABLE);       /* a tap goes to the row */
    lv_obj_remove_flag(lines, LV_OBJ_FLAG_SCROLLABLE);
    return lines;
}

/* As high as one line: LVGL ends a long text in dots then. */
static void add_line(lv_obj_t *lines, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *const line = lv_label_create(lines);
    lv_label_set_text(line, text);
    lv_label_set_long_mode(line, LV_LABEL_LONG_DOT);
    lv_obj_set_size(line, LV_PCT(100), lv_font_get_line_height(font));
    lv_obj_set_style_text_font(line, font, 0);
    lv_obj_set_style_text_color(line, color, 0);
}

lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title,
                                    const char *detail, const char *value, lv_color_t color,
                                    lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *const row = ui_create_card_item(card, icon, nullptr, nullptr);
    if (icon) lv_obj_set_style_text_color(lv_obj_get_child(row, 0), color, 0);

    const lv_font_t *const font = lv_obj_get_style_text_font(row, LV_PART_MAIN);
    const bool has_detail = detail && detail[0];
    lv_obj_t *const lines = add_lines(row);
    add_line(lines, title ? title : "", font, UI_COLOR_TEXT_PRIMARY);
    if (has_detail) add_line(lines, detail, ui_caption_font(), UI_COLOR_TEXT_SECONDARY);
    if (value) {
        lv_obj_t *const label = lv_label_create(row);
        lv_label_set_text(label, value);
        lv_obj_set_style_text_color(label, color, 0);
    }

    const int32_t second_line = has_detail ? LINE_GAP + lv_font_get_line_height(ui_caption_font()) : 0;
    lv_obj_set_style_pad_ver(row, ui_row_padding(lv_font_get_line_height(font) + second_line), 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    ui_make_row_tappable(row, cb, user_data);
    return row;
}
