/**
 * @file  picture_controls.h
 * @brief What a person can do to the test picture, by touch, by key or with a button of the board.
 */
#pragma once

#include "core/app/app_instance.h"

#include <lvgl.h>

namespace display_test {

class PictureControls {
public:
    virtual void tapped() = 0;
    virtual void held() = 0;                    /* by a finger */
    virtual void step(int steps) = 0;
    virtual void show_or_hide_words() = 0;
    virtual void leave() = 0;

protected:
    ~PictureControls() = default;
};

/* Escape and H, which do the same wherever the focus is. */
void press_key(PictureControls &controls, uint32_t key);

/* A click is the next picture and a long press leaves. false: not one of these. */
bool press_button(PictureControls &controls, AppButton button, ButtonPress press);

/* In LV_EVENT_LONG_PRESSED: Enter or the encoder is held, not a finger. */
bool is_held_by_key();

}   // namespace display_test
