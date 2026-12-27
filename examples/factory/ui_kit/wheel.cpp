#include "wheel.h"

#include "fonts.h"
#include "key_holder.h"
#include "made.h"
#include "screen_size.h"
#include "spread_page.h"
#include "theme.h"

#include <algorithm>
#include <cstdio>

std::string ui_wheel_numbers(int32_t first, int32_t count)
{
    std::string numbers;
    for (int32_t i = 0; i < count; i++) {
        char number[16];
        snprintf(number, sizeof(number), i ? "\n%02d" : "%02d", static_cast<int>(first + i));
        numbers += number;
    }
    return numbers;
}

static void set_rows(lv_obj_t *roller, const lv_font_t *font, int32_t space)
{
    lv_obj_set_style_text_font(roller, font, 0);
    lv_obj_set_style_text_line_space(roller, space, 0);
}

/* LVGL makes it as high as three rows are in the font it has at that moment. On the watch that is the smaller one of the
 * theme: the rows above and below the chosen one are cut off a little, to show that there are more. */
static void set_size(lv_obj_t *roller, int32_t width)
{
    if (ui_is_small_screen()) {
        lv_obj_set_width(roller, width * 6 / 10);
        set_rows(roller, ui_body_font(), 8);
        lv_roller_set_visible_row_count(roller, 3);
    } else {
        lv_obj_set_width(roller, width);
        lv_roller_set_visible_row_count(roller, 3);
        set_rows(roller, ui_symbol_font(), 18);
    }
}

/* Only the chosen row has a band; its neighbours fade into the page. */
static void set_look(lv_obj_t *roller)
{
    lv_obj_set_style_text_color(roller, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(roller, 0, 0);
    lv_obj_set_style_text_color(roller, UI_COLOR_TEXT_PRIMARY, LV_PART_SELECTED);
    lv_obj_set_style_bg_color(roller, UI_COLOR_CARD_FOCUS, LV_PART_SELECTED);
    lv_obj_set_style_bg_opa(roller, LV_OPA_COVER, LV_PART_SELECTED);
    lv_obj_set_style_radius(roller, 16, LV_PART_SELECTED);
}

lv_obj_t *ui_create_wheel(lv_obj_t *row, const Wheel &wheel)
{
    const std::string numbers = wheel.words ? std::string() : ui_wheel_numbers(wheel.first, wheel.count);
    lv_obj_t *const roller = ui_made(lv_roller_create(row));
    lv_roller_set_options(roller, wheel.words ? wheel.words : numbers.c_str(),
                          wheel.ends == WheelEnds::Joined ? LV_ROLLER_MODE_INFINITE : LV_ROLLER_MODE_NORMAL);
    const int32_t last = static_cast<int32_t>(lv_roller_get_option_count(roller)) - 1;
    const int32_t chosen = std::max<int32_t>(0, std::min(wheel.value - wheel.first, last));
    lv_roller_set_selected(roller, static_cast<uint32_t>(chosen), LV_ANIM_OFF);
    lv_obj_set_user_data(roller, reinterpret_cast<void *>(static_cast<intptr_t>(wheel.first)));
    set_size(roller, wheel.width);
    set_look(roller);
    if (!ui_are_there_keys()) lv_group_remove_obj(roller);
    return roller;
}

int32_t ui_wheel_value(const lv_obj_t *wheel)
{
    const intptr_t first = reinterpret_cast<intptr_t>(lv_obj_get_user_data(const_cast<lv_obj_t *>(wheel)));
    return static_cast<int32_t>(first + static_cast<intptr_t>(lv_roller_get_selected(wheel)));
}

lv_obj_t *ui_create_wheel_row(lv_obj_t *content)
{
    lv_obj_t *const row = ui_create_plain_row(content, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 14, 0);
    return row;
}

lv_obj_t *ui_create_wheel_colon(lv_obj_t *row)
{
    lv_obj_t *const colon = ui_made(lv_label_create(row));
    lv_label_set_text(colon, ":");
    lv_obj_set_style_text_font(colon, ui_is_small_screen() ? ui_body_font() : ui_number_font(), 0);
    lv_obj_set_style_text_color(colon, UI_COLOR_TEXT_PRIMARY, 0);
    return colon;
}
