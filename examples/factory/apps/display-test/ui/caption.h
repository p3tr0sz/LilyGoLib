/**
 * @file  caption.h
 * @brief The name of the picture and what a finger does, on the picture for two seconds.
 */
#pragma once

#include "ui_kit/owned.h"

namespace display_test {

class Caption {
public:
    void build(lv_obj_t *root);             /* hidden */
    void show();                            /* for two seconds from now */
    void hide();
    bool is_shown() const;
    lv_obj_t *name() const { return name_; }

    /* The two seconds do not run while the display is dark, and begin again with the light. */
    void screen_off();
    void screen_on();

private:
    void build_box(lv_obj_t *root);

    lv_obj_t *box_ = nullptr, *name_ = nullptr;
    OwnedTimer hides_;
};

}   // namespace display_test
