#include "recent_buttons.h"

#include "length_buttons.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/try_build.h"

namespace timer {

void RecentButtons::build(lv_obj_t *parent, int32_t button_size, const RecentLengths &lengths, lv_event_cb_t tapped,
                          void *user_data)
{
    grid_ = add_length_grid(parent, 16, 8);
    button_size_ = button_size;
    tapped_ = tapped;
    user_data_ = user_data;
    add_buttons(lengths);
}

void RecentButtons::show(const RecentLengths &lengths)
{
    if (lengths == shown_) return;
    const uint32_t old_ones = lv_obj_get_child_count(grid_);
    if (!ui_try_build(grid_, [&](lv_obj_t *) { add_buttons(lengths); })) return;
    for (uint32_t i = 0; i < old_ones; i++) lv_obj_delete(lv_obj_get_child(grid_, 0));
}

void RecentButtons::add_buttons(const RecentLengths &lengths)
{
    const bool has_any = lengths != RecentLengths{};        /* a damaged one reads as 0, also the first */
    if (has_any) lv_obj_set_width(ui_made(ui_create_caption(grid_, "Recent")), LV_PCT(100));
    for (const uint32_t seconds : lengths) {
        if (seconds) add_length_button(grid_, button_size_, seconds, tapped_, user_data_);
    }
    lv_obj_set_flag(grid_, LV_OBJ_FLAG_HIDDEN, !has_any);
    shown_ = lengths;
}

}   // namespace timer
