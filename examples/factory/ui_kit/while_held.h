/**
 * @file  while_held.h
 * @brief Something that lasts as long as a control is held down, like push-to-talk.
 */
#pragma once

#include <lvgl.h>

struct WhileHeld {
    void (*started)();
    void (*ended)();        /* Once after every start */
};

/* ended runs however the press ends: the finger is lifted, the control loses the touch or the focus, LVGL drops
 * it (a back swipe that started on the control), or the control is deleted. When an app closes, that is before
 * the app is gone. what must outlive the control. */
void while_held(lv_obj_t *obj, const WhileHeld &what);
