#include "pressed.h"

#include <lvgl.h>

bool ui_is_something_pressed()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (lv_indev_get_state(input) == LV_INDEV_STATE_PRESSED) return true;
    }
    return false;
}

void ui_let_go_of_fingers()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        const lv_indev_type_t type = lv_indev_get_type(input);
        if (type != LV_INDEV_TYPE_POINTER && type != LV_INDEV_TYPE_BUTTON) continue;
        if (lv_indev_get_state(input) != LV_INDEV_STATE_RELEASED) lv_indev_wait_release(input);
        lv_indev_reset(input, nullptr);
    }
}
