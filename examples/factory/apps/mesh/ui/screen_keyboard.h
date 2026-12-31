/**
 * @file  screen_keyboard.h
 * @brief The keyboard on the screen for the text fields of one page, on boards that have neither keys nor a page for typing.
 */
#pragma once

#include "ui_kit/keyboard.h"

#include <lvgl.h>

namespace mesh {

class ScreenKeyboard {
public:
    /* For each new page, before its fields. */
    void begin(lv_obj_t *page);

    /* A field that is in its row already. Does nothing on a board that needs no such keyboard. */
    void serve(lv_obj_t *field);

    bool is_shown() const { return keyboard_ && !lv_obj_has_flag(keyboard_, LV_OBJ_FLAG_HIDDEN); }

private:
    static void field_cb(lv_event_t *event);
    void hide() { ui_soft_keyboard_hide(keyboard_, &lift_); }

    lv_obj_t *page_ = nullptr;
    lv_obj_t *keyboard_ = nullptr;
    ui_soft_keyboard_lift_t lift_ = { nullptr, nullptr, -1 };
};

}   // namespace mesh
