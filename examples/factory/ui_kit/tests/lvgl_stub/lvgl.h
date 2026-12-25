/* The names of LVGL's events, for host tests of ui_kit code that only looks at the event code. */
#pragma once

typedef enum {
    LV_EVENT_ALL,
    LV_EVENT_PRESSED,
    LV_EVENT_PRESSING,
    LV_EVENT_PRESS_LOST,
    LV_EVENT_SHORT_CLICKED,
    LV_EVENT_LONG_PRESSED,
    LV_EVENT_LONG_PRESSED_REPEAT,
    LV_EVENT_CLICKED,
    LV_EVENT_RELEASED,
    LV_EVENT_SCROLL_BEGIN,
    LV_EVENT_SCROLL,
    LV_EVENT_INDEV_RESET,
    LV_EVENT_STATE_CHANGED,
    LV_EVENT_DELETE,
} lv_event_code_t;
