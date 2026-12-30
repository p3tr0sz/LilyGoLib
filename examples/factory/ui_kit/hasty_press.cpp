#include "hasty_press.h"

#include <cstdint>
#include <initializer_list>

static constexpr uint32_t HASTY_MS = 500;
static constexpr lv_obj_flag_t WAS_HASTY = LV_OBJ_FLAG_USER_1;      /* the press that is not over yet */

static void hasty_press_cb(lv_event_t *event)
{
    lv_obj_t *const button = lv_event_get_current_target_obj(event);
    const uint32_t shown_at = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
    switch (lv_event_get_code(event)) {
    case LV_EVENT_PRESSED:
        if (lv_tick_elaps(shown_at) < HASTY_MS) lv_obj_add_flag(button, WAS_HASTY);
        return;
    case LV_EVENT_CLICKED:
        if (lv_obj_has_flag(button, WAS_HASTY)) lv_event_stop_processing(event);
        break;
    default:                            /* the press was taken away, and no click follows from it */
        break;
    }
    lv_obj_remove_flag(button, WAS_HASTY);
}

void ui_ignore_hasty_presses(lv_obj_t *button)
{
    void *const shown_at = reinterpret_cast<void *>(static_cast<uintptr_t>(lv_tick_get()));
    const auto clicked_first = static_cast<lv_event_code_t>(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS);
    for (const lv_event_code_t code : { LV_EVENT_PRESSED, clicked_first, LV_EVENT_PRESS_LOST, LV_EVENT_INDEV_RESET }) {
        lv_obj_add_event_cb(button, hasty_press_cb, code, shown_at);
    }
}
