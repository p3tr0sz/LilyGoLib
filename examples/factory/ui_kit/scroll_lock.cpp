#include "scroll_lock.h"

#include "widget_life.h"

static constexpr uint8_t MOST_PARENTS = 8;
static lv_obj_t *s_locked[MOST_PARENTS];
static uint8_t s_count = 0;

void ui_unlock_scroll()
{
    for (uint8_t i = 0; i < s_count; i++) {
        if (ui_exists(s_locked[i])) lv_obj_add_flag(s_locked[i], LV_OBJ_FLAG_SCROLLABLE);
    }
    s_count = 0;
}

void ui_lock_scroll_around(lv_obj_t *control)
{
    ui_unlock_scroll();
    for (lv_obj_t *around = lv_obj_get_parent(control); around && s_count < MOST_PARENTS; around = lv_obj_get_parent(around)) {
        if (!lv_obj_has_flag(around, LV_OBJ_FLAG_SCROLLABLE)) continue;
        s_locked[s_count++] = around;
        lv_obj_remove_flag(around, LV_OBJ_FLAG_SCROLLABLE);
    }
}
