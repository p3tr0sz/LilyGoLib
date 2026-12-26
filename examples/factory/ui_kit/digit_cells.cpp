#include "digit_cells.h"

#include "labels.h"
#include "made.h"

static int32_t widest_digit(const lv_font_t *font)
{
    int32_t width = 0;
    for (uint32_t digit = '0'; digit <= '9'; digit++) {
        width = LV_MAX(width, static_cast<int32_t>(lv_font_get_glyph_width(font, digit, 0)));
    }
    return width;
}

static lv_obj_t *add_row(lv_obj_t *parent)
{
    lv_obj_t *row = ui_made(lv_obj_create(parent));
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);
    return row;
}

static lv_obj_t *add_mark(lv_obj_t *row, const DigitLook &look, const char *text)
{
    lv_obj_t *cell = ui_made(lv_label_create(row));
    lv_label_set_text(cell, text);
    lv_obj_set_style_text_font(cell, look.font, 0);
    lv_obj_set_style_text_color(cell, look.color, 0);
    return cell;
}

static lv_obj_t *add_digit(lv_obj_t *row, const DigitLook &look, int32_t width)
{
    lv_obj_t *cell = add_mark(row, look, "0");
    lv_obj_set_width(cell, width);
    lv_obj_set_style_text_align(cell, LV_TEXT_ALIGN_CENTER, 0);
    return cell;
}

/* 0 to 99 */
static void show_number(lv_obj_t *tens, lv_obj_t *ones, uint32_t number)
{
    const char ten[] = { static_cast<char>('0' + number / 10), 0 };
    const char one[] = { static_cast<char>('0' + number % 10), 0 };
    ui_label_set_text_if_changed(tens, ten);
    ui_label_set_text_if_changed(ones, one);
}

/* LVGL draws a widget again when it is told what it already is. */
static void set_hidden(lv_obj_t *cell, bool is_hidden)
{
    if (lv_obj_has_flag(cell, LV_OBJ_FLAG_HIDDEN) != is_hidden) lv_obj_set_flag(cell, LV_OBJ_FLAG_HIDDEN, is_hidden);
}

lv_obj_t *TimeCells::build(lv_obj_t *parent, const DigitLook &look)
{
    lv_obj_t *row = add_row(parent);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    const int32_t width = widest_digit(look.font);
    for (int i = 0; i < CELLS; i++) {
        const bool is_colon = i == COLON_1 || i == COLON_2;
        cells_[i] = is_colon ? add_mark(row, look, ":") : add_digit(row, look, width);
    }
    show(0);
    return row;
}

void TimeCells::show(uint32_t seconds)
{
    if (!cells_[H10]) return;
    if (seconds > MOST_S) seconds = MOST_S;
    const uint32_t hours = seconds / 3600;
    show_number(cells_[H10], cells_[H1], hours);
    show_number(cells_[M10], cells_[M1], seconds / 60 % 60);
    show_number(cells_[S10], cells_[S1], seconds % 60);
    set_hidden(cells_[H10], hours < 10);
    set_hidden(cells_[H1], hours == 0);
    set_hidden(cells_[COLON_1], hours == 0);
}

lv_obj_t *HundredthCells::build(lv_obj_t *parent, const DigitLook &look)
{
    lv_obj_t *row = add_row(parent);
    const int32_t width = widest_digit(look.font);
    add_mark(row, look, ".");
    tens_ = add_digit(row, look, width);
    ones_ = add_digit(row, look, width);
    return row;
}

void HundredthCells::show(uint32_t milliseconds)
{
    if (tens_ && ones_) show_number(tens_, ones_, milliseconds / 10 % 100);
}
