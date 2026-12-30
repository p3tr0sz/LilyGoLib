#include "screen_keyboard.h"

#include "ui_kit/made.h"
#include "ui_kit/value_row.h"

#include <initializer_list>

namespace mesh {

void ScreenKeyboard::begin(lv_obj_t *page)
{
    page_ = page;
    keyboard_ = nullptr;
    lift_ = { nullptr, nullptr, -1 };
}

void ScreenKeyboard::serve(lv_obj_t *field)
{
    if (ui_is_value_row(field) || !ui_soft_keyboard_should_open()) return;
    if (!keyboard_) {
        keyboard_ = ui_made(lv_keyboard_create(page_));
        lv_obj_add_flag(keyboard_, LV_OBJ_FLAG_HIDDEN);
    }
    for (const lv_event_code_t code : { LV_EVENT_CLICKED, LV_EVENT_READY, LV_EVENT_CANCEL, LV_EVENT_DEFOCUSED }) {
        lv_obj_add_event_cb(field, field_cb, code, this);
    }
}

void ScreenKeyboard::field_cb(lv_event_t *event)
{
    ScreenKeyboard &self = *static_cast<ScreenKeyboard *>(lv_event_get_user_data(event));
    lv_obj_t *const field = lv_event_get_target_obj(event);
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        ui_soft_keyboard_show(self.keyboard_, field, lv_obj_get_parent(field), &self.lift_);
    } else {
        self.hide();
    }
}

}   // namespace mesh
