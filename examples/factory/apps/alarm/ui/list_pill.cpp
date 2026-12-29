#include "list_pill.h"

#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace alarms {

static constexpr int32_t HEIGHT = 96;

lv_obj_t *add_list_pill(lv_obj_t *list)
{
    lv_obj_t *const pill = ui_made(lv_obj_create(list));
    lv_obj_add_style(pill, ui_card_style(), 0);
    lv_obj_set_size(pill, LV_PCT(100), HEIGHT);
    lv_obj_set_style_radius(pill, HEIGHT / 2, 0);
    lv_obj_set_style_pad_hor(pill, 32, 0);
    lv_obj_set_style_pad_ver(pill, 0, 0);
    lv_obj_set_style_pad_column(pill, 16, 0);
    lv_obj_set_flex_flow(pill, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(pill, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(pill, LV_OBJ_FLAG_SCROLLABLE);
    return pill;
}

lv_obj_t *add_small_label(lv_obj_t *parent) { return ui_made(ui_create_caption(parent, "")); }

void show_if(lv_obj_t *widget, bool is_shown)
{
    if (lv_obj_has_flag(widget, LV_OBJ_FLAG_HIDDEN) == is_shown) lv_obj_set_flag(widget, LV_OBJ_FLAG_HIDDEN, !is_shown);
}

}   // namespace alarms
