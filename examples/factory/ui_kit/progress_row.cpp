#include "progress_row.h"

#include "cards.h"
#include "labels.h"
#include "made.h"
#include "screen_size.h"
#include "styles.h"
#include "theme.h"

namespace {

struct BarSizes {
    int32_t height, above_edge;             /* of the row, in its padding */
};
constexpr BarSizes ON_WATCH{ 8, 10 }, ON_SMALL_SCREEN{ 4, 1 };

lv_obj_t *add_bar(lv_obj_t *row)
{
    const BarSizes &sizes = ui_is_small_screen() ? ON_SMALL_SCREEN : ON_WATCH;
    lv_obj_t *const bar = ui_made(lv_bar_create(row));
    lv_obj_add_flag(bar, LV_OBJ_FLAG_FLOATING);
    lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(bar, &ui_styles.slider_track, LV_PART_MAIN);
    lv_obj_add_style(bar, ui_accent_button_style(), LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_set_size(bar, LV_PCT(100), sizes.height);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, lv_obj_get_style_pad_bottom(row, LV_PART_MAIN) - sizes.above_edge);
    return bar;
}

}   // namespace

lv_obj_t *ProgressRow::build(lv_obj_t *card, const char *icon, const char *title, const char *text)
{
    lv_obj_t *const row = ui_made(ui_create_card_info(card, icon, title, text));
    text_ = ui_row_control(row);
    bar_ = add_bar(row);
    return row;
}

void ProgressRow::show(const char *text)
{
    ui_label_set_text_if_changed(text_, text);
    lv_obj_add_flag(bar_, LV_OBJ_FLAG_HIDDEN);
}

void ProgressRow::show(const char *text, int32_t percent)
{
    ui_label_set_text_if_changed(text_, text);
    lv_bar_set_value(bar_, percent, LV_ANIM_OFF);           /* whoever is busy has no time to move it */
    lv_obj_remove_flag(bar_, LV_OBJ_FLAG_HIDDEN);
}
