/**
 * @file  board_input.h
 * @brief What a person has to work this board with, for the parts of ui_kit/ that differ with it.
 */
#pragma once

#include <lvgl.h>

struct BoardInput {
    bool has_touch;
    /* The keys of a board that may have some. They are off while nobody types, unless Backspace is the way back. These
     * three are given. */
    bool (*has_keys)();
    void (*turn_keys_on)();
    void (*turn_keys_off)();
    /* Whether Backspace goes back, as the person has set it. nullptr on a board where it never does. */
    bool (*is_backspace_back)();
};

/* For the start of the firmware, before the first widget. Until then: touch, and no keys. */
void ui_set_board_input(const BoardInput &input);
const BoardInput &ui_board_input();

/* Which kind of device is just sending `event`; LV_INDEV_TYPE_NONE when it is none. */
lv_indev_type_t ui_device_behind(lv_event_t *event);
