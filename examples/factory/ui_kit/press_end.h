/**
 * @file  press_end.h
 * @brief Which of LVGL's events end a press on a control.
 *
 * Whatever starts when a control is pressed must stop at every one of them, not only at the release.
 */
#pragma once

#include <cstdint>
#include <lvgl.h>

enum class PressEnd : uint8_t {
    None,       /* The event does not end a press */
    Lifted,     /* The finger was lifted from the control */
    Taken,      /* The touch now belongs to something else, or LVGL dropped it */
};

PressEnd press_end(lv_event_code_t code);
