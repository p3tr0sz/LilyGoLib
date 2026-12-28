#include "column.h"

#include "ui_kit/made.h"

namespace timer {

lv_obj_t *add_column(lv_obj_t *parent)
{
    lv_obj_t *const column = ui_made(lv_obj_create(parent));
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(column, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(column, LV_OBJ_FLAG_SCROLLABLE);
    return column;
}

}   // namespace timer
