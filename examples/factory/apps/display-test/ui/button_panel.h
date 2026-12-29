/**
 * @file  button_panel.h
 * @brief The name of the picture over four buttons: previous, next, hide, leave.
 */
#pragma once

#include "picture_controls.h"

#include <lvgl.h>

#include <array>

namespace display_test {

class ButtonPanel {
public:
    explicit ButtonPanel(PictureControls &controls) : controls_(controls) {}

    void build(lv_obj_t *root);             /* its buttons go into the default group */
    void show();                            /* "Next" gets the focus */
    void hide();                            /* the focus must be elsewhere by then */
    bool is_shown() const;
    lv_obj_t *name() const { return name_; }

private:
    enum Button { Previous, Next, Hide, Leave, COUNT };

    void add_button(Button which, int32_t x, int32_t width);
    static void clicked_cb(lv_event_t *event);
    static void held_cb(lv_event_t *event);
    static void key_cb(lv_event_t *event);

    PictureControls &controls_;
    lv_obj_t *box_ = nullptr, *name_ = nullptr;
    std::array<lv_obj_t *, COUNT> buttons_ = {};
};

}   // namespace display_test
