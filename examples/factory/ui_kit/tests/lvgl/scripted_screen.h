/**
 * @file  scripted_screen.h
 * @brief LVGL without a watch: a screen nobody sees, input the test moves, and a clock only the test advances.
 */
#pragma once

#include "ui_kit/hold_to_confirm.h"     /* brings LVGL, which tests may not include themselves */

struct ScriptedInput {
    lv_indev_t *device;
    lv_point_t point;
    bool down;
    int16_t turned;     /* steps of an encoder, for the next time LVGL reads it */
    uint32_t key = LV_KEY_ENTER;        /* the one that press() presses, on a keyboard */
};

class ScriptedScreen {
public:
    /* LVGL is started once, all tests use the same one. */
    static ScriptedScreen &get();

    ScriptedInput finger{}, encoder{}, keyboard{};
    lv_group_t *group = nullptr;        /* what the encoder and the keyboard act on */

    void run(uint32_t ms);
    /* The clock goes on, but LVGL does not get to run. */
    void stall(uint32_t ms) { now_ms_ += ms; }

    void press(ScriptedInput &input, int32_t x = 0, int32_t y = 0);
    void slide(ScriptedInput &input, int32_t dx, int32_t dy, uint32_t ms);
    void lift(ScriptedInput &input);

private:
    ScriptedScreen();
    void add_input(ScriptedInput &input, lv_indev_type_t type);

    static uint32_t now_ms_;
};
