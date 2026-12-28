/**
 * @file  length_buttons.h
 * @brief Round buttons, three to a row, each of which stands for a length. What makes them throws std::bad_alloc.
 */
#pragma once

#include <lvgl.h>

#include <cstdint>

namespace timer {

/* An empty grid inside the margins of the page. */
lv_obj_t *add_length_grid(lv_obj_t *parent, int32_t space_above, int32_t space_between_rows);

/* How large three to a row may be. Ask while the grid is shown. */
int32_t length_button_size(lv_obj_t *grid);

/* A tap gives `tapped` user_data; tapped_length_s() says which length it was. */
void add_length_button(lv_obj_t *grid, int32_t size, uint32_t seconds, lv_event_cb_t tapped, void *user_data);
uint32_t tapped_length_s(lv_event_t *event);

}   // namespace timer
