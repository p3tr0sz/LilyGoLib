#include "angle_numbers.h"

#include "ui_kit/labels.h"
#include "ui_kit/owned.h"
#include "ui_kit/theme.h"

#include <cstdio>

namespace motion_sensor {

static constexpr int32_t LEAST_ROOM = 8;        /* above and below the column */
static constexpr char WIDEST_NUMBER[] = "-144.8";

void AngleNumbers::build(lv_obj_t *card, const Fonts &fonts)
{
    column_ = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(column_);
    lv_obj_set_size(column_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(column_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(column_, 2, 0);
    lv_obj_remove_flag(column_, LV_OBJ_FLAG_CLICKABLE);

    roll_ = add("Roll");
    pitch_ = add("Pitch");
    heading_ = add("Heading");
    set_font(fonts.usual);

    lv_obj_update_layout(card);
    if (lv_obj_get_height(column_) + 2 * LEAST_ROOM > lv_obj_get_height(card)) set_font(fonts.on_low_card);

    lv_obj_update_layout(card);
    /* Narrower numbers leave it as wide, so what stands beside it does not move. */
    lv_obj_set_width(column_, lv_obj_get_width(column_));
}

lv_obj_t *AngleNumbers::add(const char *name)
{
    const bool is_first = lv_obj_get_child_count(column_) == 0;
    lv_obj_t *caption = ui_made(ui_create_caption(column_, name));
    if (!is_first) lv_obj_set_style_pad_top(caption, 8, 0);
    lv_obj_t *number = ui_made(lv_label_create(column_));
    lv_label_set_text_static(number, WIDEST_NUMBER);
    return number;
}

void AngleNumbers::set_font(const lv_font_t *font)
{
    for (lv_obj_t *number : { roll_, pitch_, heading_ }) lv_obj_set_style_text_font(number, font, 0);
}

void AngleNumbers::take_colors_of_theme()
{
    for (lv_obj_t *number : { roll_, pitch_, heading_ }) lv_obj_set_style_text_color(number, UI_COLOR_ACCENT, 0);
}

static void show_angle(lv_obj_t *number, float degrees)
{
    char text[16];
    snprintf(text, sizeof(text), "%.1f", degrees);
    ui_label_set_text_if_changed(number, text);
}

void AngleNumbers::show(const MotionSnapshot &now)
{
    if (!now.is_valid) {
        for (lv_obj_t *number : { roll_, pitch_, heading_ }) ui_label_set_text_if_changed(number, "--");
        return;
    }
    show_angle(roll_, now.roll);
    show_angle(pitch_, now.pitch);
    show_angle(heading_, now.heading);
}

}   // namespace motion_sensor
