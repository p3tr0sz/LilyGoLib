#include "running_time.h"

#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace stopwatch {

static constexpr int32_t SMALL_TEXT_LIFT = 6;      /* onto the line the big digits stand on */

void RunningTime::build(lv_obj_t *row)
{
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_top(row, 12, 0);
    const DigitLook small = { ui_symbol_font(), UI_COLOR_TEXT_SECONDARY };

    many_hours_ = ui_made(lv_label_create(row));
    lv_label_set_text(many_hours_, "");
    lv_obj_set_style_text_font(many_hours_, small.font, 0);
    lv_obj_set_style_text_color(many_hours_, small.color, 0);
    lv_obj_set_style_pad_bottom(many_hours_, SMALL_TEXT_LIFT, 0);

    time_.build(row, { ui_clock_font(), UI_COLOR_TEXT_PRIMARY });
    lv_obj_set_style_pad_bottom(hundredths_.build(row, small), SMALL_TEXT_LIFT, 0);
}

void RunningTime::show(uint64_t milliseconds)
{
    const uint32_t seconds = static_cast<uint32_t>(milliseconds / 1000);
    const bool has_many_hours = seconds > TimeCells::MOST_S;
    char hours[16] = "";
    if (has_many_hours) lv_snprintf(hours, sizeof(hours), "%" LV_PRIu32 " h ", seconds / 3600);
    ui_label_set_text_if_changed(many_hours_, hours);
    time_.show(has_many_hours ? seconds % 3600 : seconds);
    hundredths_.show(static_cast<uint32_t>(milliseconds % 1000));
}

}   // namespace stopwatch
