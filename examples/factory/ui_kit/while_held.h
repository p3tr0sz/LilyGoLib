/**
 * @file  while_held.h
 * @brief Something that lasts as long as a control is held down, like push-to-talk.
 */
#pragma once

#include <lvgl.h>

struct WhileHeld {
    void (*started)();
    void (*ended)();        /* Also without a start before it, and more than once per press */
};

/* ended runs however the press ends: the finger is lifted, the control loses the touch, LVGL drops it (a back
 * swipe that started on the control), or the control is deleted. what must outlive the control. */
void while_held(lv_obj_t *obj, const WhileHeld &what);
