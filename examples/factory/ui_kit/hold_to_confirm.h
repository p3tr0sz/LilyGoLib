/**
 * @file  hold_to_confirm.h
 * @brief Turns a tap on a control into press-and-hold, for actions that can't be undone.
 */
#pragma once

#include <lvgl.h>

/* What a hold needs from the rest of the UI. */
struct HoldSurroundings {
    void (*confirmed)();                        /* Held long enough; the action follows */
    void (*show_hint)(const char *hint);
    bool (*page_is_moving)(lv_obj_t *obj);      /* The page that contains obj follows a back swipe */
};

/* The control's own LV_EVENT_CLICKED handlers run only after a full hold; a tap shows the hint. A control that is hidden,
 * or covered where the finger came down, before the time is over does neither.
 * hint and surroundings must outlive the control. Without memory for the hold the control does nothing at all: it and
 * the parts it has by then take no touch and no key until its page is built again. A tap there goes to what lies behind, for
 * example a row that can be tapped. */
void hold_to_confirm(lv_obj_t *obj, const char *hint, const HoldSurroundings &surroundings);
