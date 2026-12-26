#include "device_picker.h"

namespace ble_scanner {

bool is_something_pressed()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (lv_indev_get_state(input) == LV_INDEV_STATE_PRESSED) return true;
    }
    return false;
}

}   // namespace ble_scanner
