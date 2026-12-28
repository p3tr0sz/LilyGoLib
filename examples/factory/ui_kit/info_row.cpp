/* A row of a card with a value to read. On the watch a long one gets a line of its own. */
#include "cards.h"
#include "screen_size.h"
#include "text_size.h"
#include "theme.h"

/* What comes before the value in the row, with the gaps. */
static int32_t width_before(lv_obj_t *row, lv_obj_t *value)
{
    const int32_t gap = lv_obj_get_style_pad_column(row, LV_PART_MAIN);
    int32_t width = 0;
    for (int32_t i = 0; i < lv_obj_get_index(value); i++) {
        lv_obj_t *const before = lv_obj_get_child(row, i);
        if (!lv_obj_has_flag(before, LV_OBJ_FLAG_HIDDEN)) width += lv_obj_get_width(before) + gap;
    }
    return width;
}

static int32_t width_on_one_line(lv_obj_t *label)
{
    lv_point_t size;
    lv_text_get_size(&size, lv_label_get_text(label), lv_obj_get_style_text_font(label, LV_PART_MAIN),
                     lv_obj_get_style_text_letter_space(label, LV_PART_MAIN),
                     lv_obj_get_style_text_line_space(label, LV_PART_MAIN), LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

/* Below the title, from where the title begins. As wide as its text, so that a shorter one changes the size and is
 * looked at again. */
static void put_below_title(lv_obj_t *row, lv_obj_t *value)
{
    const bool has_icon = lv_obj_get_index(value) > 1;
    const int32_t gap = lv_obj_get_style_pad_column(row, LV_PART_MAIN);
    const int32_t indent = has_icon ? lv_obj_get_width(lv_obj_get_child(row, 0)) + gap : 0;
    lv_obj_add_flag(value, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(row, 4, 0);
    lv_obj_set_flex_grow(value, 0);
    lv_obj_set_width(value, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(value, lv_obj_get_content_width(row) - indent, 0);
    lv_obj_set_style_margin_left(value, indent, 0);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_LEFT, 0);
}

static void put_beside_title(lv_obj_t *row, lv_obj_t *value)
{
    lv_obj_remove_flag(value, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_max_width(value, LV_COORD_MAX, 0);
    lv_obj_set_style_margin_left(value, 0, 0);
    lv_obj_set_flex_grow(value, 1);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
}

/* Beside the title a long value would have to break in the middle of a word. The size changes with the text and with the
 * room for it. */
static void fit_cb(lv_event_t *event)
{
    lv_obj_t *const value = lv_event_get_target_obj(event), *const row = lv_obj_get_parent(value);
    const int32_t room = lv_obj_get_content_width(row);
    if (room <= 0) return;                          /* not laid out yet */
    const bool is_too_long = width_on_one_line(value) > room - width_before(row, value);
    if (is_too_long == lv_obj_has_flag(value, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK)) return;
    if (is_too_long) put_below_title(row, value);
    else put_beside_title(row, value);
}

lv_obj_t *ui_create_card_info(lv_obj_t *card, const char *icon, const char *title, const char *value)
{
    lv_obj_t *const label = lv_label_create(lv_obj_create(card));       /* ui_create_card_item() takes it out of there */
    lv_label_set_text(label, value ? value : "--");
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    ui_use_chosen_text_size(label);
    lv_obj_set_flex_grow(label, 1);
    if (!ui_is_small_screen()) lv_obj_add_event_cb(label, fit_cb, LV_EVENT_SIZE_CHANGED, nullptr);
    return ui_create_card_item(card, icon, title, label);
}
