#include "day_bars.h"

#include "apps/steps/domain/bar_fill.h"
#include "apps/steps/domain/day_name.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"

#include <algorithm>

namespace steps {

static constexpr int32_t BAR_HEIGHT = 12;
static constexpr int32_t BETWEEN_COLUMNS = 14, BETWEEN_ROWS = 10;
/* As wide as anything that stands there, so that all bars begin and end at the same place. */
static constexpr char WIDEST_NAME[] = "Wed", WIDEST_NUMBER[] = "0000000";

static lv_obj_t *add_column(lv_obj_t *row, const char *widest)
{
    lv_obj_t *const label = ui_made(ui_create_caption(row, widest));
    lv_obj_update_layout(label);
    lv_obj_set_width(label, lv_obj_get_width(label));
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    return label;
}

static lv_obj_t *add_bar(lv_obj_t *row)
{
    lv_obj_t *const bar = ui_made(lv_bar_create(row));
    lv_obj_add_style(bar, &ui_styles.slider_track, LV_PART_MAIN);
    lv_obj_add_style(bar, ui_accent_button_style(), LV_PART_INDICATOR);
    for (const lv_part_t part : { LV_PART_MAIN, LV_PART_INDICATOR }) lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, part);
    lv_obj_set_height(bar, BAR_HEIGHT);
    lv_obj_set_flex_grow(bar, 1);
    lv_bar_set_range(bar, 0, FULL_BAR);
    return bar;
}

DayBars::Row DayBars::add_row(lv_obj_t *card)
{
    lv_obj_t *const line = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(line);
    lv_obj_set_size(line, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(line, BETWEEN_COLUMNS, 0);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_CLICKABLE);
    Row row;
    row.name = add_column(line, WIDEST_NAME);
    row.bar = add_bar(line);
    row.steps = add_column(line, WIDEST_NUMBER);
    lv_obj_set_style_text_align(row.steps, LV_TEXT_ALIGN_RIGHT, 0);
    return row;
}

void DayBars::build(lv_obj_t *page)
{
    card_ = ui_made(ui_create_card(page, nullptr));
    lv_obj_set_style_pad_row(card_, BETWEEN_ROWS, 0);
    for (Row &row : rows_) row = add_row(card_);
    for (lv_obj_t *const label : { rows_.back().name, rows_.back().steps }) {
        lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    }
}

void DayBars::show(const LastDays &days)
{
    uint32_t highest = 0;
    for (const std::optional<uint32_t> &steps : days.steps) highest = std::max(highest, steps.value_or(0));
    int32_t day = days.today - static_cast<int32_t>(LastDays::COUNT) + 1;
    for (size_t i = 0; i < LastDays::COUNT; i++, day++) {
        const std::optional<uint32_t> &steps = days.steps[i];
        char number[12] = "--";
        if (steps) lv_snprintf(number, sizeof(number), "%" LV_PRIu32, *steps);
        ui_label_set_text_if_changed(rows_[i].name, short_day_name(day));
        ui_label_set_text_if_changed(rows_[i].steps, number);
        lv_bar_set_value(rows_[i].bar, bar_fill(steps.value_or(0), highest), LV_ANIM_OFF);
    }
}

}   // namespace steps
