/**
 * @file  column.h
 * @brief A part of the page that is shown and hidden as a whole.
 */
#pragma once

#include <lvgl.h>

namespace timer {

/* As wide as the page, with everything in its middle, and without a look of its own. Throws std::bad_alloc. */
lv_obj_t *add_column(lv_obj_t *parent);

}   // namespace timer
