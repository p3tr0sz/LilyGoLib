#include "picture_controls.h"

namespace display_test {

void press_key(PictureControls &controls, uint32_t key)
{
    if (key == LV_KEY_ESC) controls.leave();
    else if (key == 'h' || key == 'H') controls.show_or_hide_words();
}

bool press_button(PictureControls &controls, AppButton button, ButtonPress press)
{
    if (button != AppButton::Boot) return false;
    switch (press) {
        case ButtonPress::Click: controls.step(1); return true;
        case ButtonPress::LongPress: controls.leave(); return true;
        case ButtonPress::DoubleClick: return false;
    }
    return false;
}

bool is_held_by_key()
{
    const lv_indev_t *const input = lv_indev_active();
    return input && lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER;
}

}   // namespace display_test
