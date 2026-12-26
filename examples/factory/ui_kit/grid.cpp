/* The grid of equal cells of cards.h. */
#include "cards.h"

lv_obj_t *ui_create_grid(lv_obj_t *parent, int32_t gap)
{
    lv_obj_t *grid = lv_obj_create(parent);
    lv_obj_remove_style_all(grid);
    lv_obj_set_size(grid, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(grid, gap, 0);
    lv_obj_set_style_pad_row(grid, gap, 0);
    lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
    return grid;
}

int32_t ui_grid_cell_size(lv_obj_t *grid, uint8_t cols, int32_t max_cell)
{
    if (cols == 0) cols = 1;
    /* The grid's width comes from its parents' layout: settle it first. */
    lv_obj_update_layout(grid);
    const int32_t gap = lv_obj_get_style_pad_column(grid, LV_PART_MAIN);
    int32_t cell = (lv_obj_get_content_width(grid) - (cols - 1) * gap) / cols;
    if (max_cell > 0 && cell > max_cell) cell = max_cell;
    return cell > 1 ? cell : 1;
}
