#include "press_end.h"

PressEnd press_end(lv_event_code_t code)
{
    switch (code) {
    case LV_EVENT_RELEASED:
        return PressEnd::Lifted;
    case LV_EVENT_PRESS_LOST:
    case LV_EVENT_INDEV_RESET:      /* lv_indev_reset(), e.g. after a back swipe: no other event comes */
        return PressEnd::Taken;
    default:
        return PressEnd::None;
    }
}

bool held_after(lv_event_code_t code, bool held)
{
    if (code == LV_EVENT_PRESSED) return true;
    /* A click comes after the release, so nobody holds the control any more. */
    if (code == LV_EVENT_CLICKED || press_end(code) != PressEnd::None) return false;
    return held;
}
