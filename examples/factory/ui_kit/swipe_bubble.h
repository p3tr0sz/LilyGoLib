/**
 * @file  swipe_bubble.h
 * @brief The round arrow that comes in from the edge under a back swipe on a small screen, where the page itself stays.
 */
#pragma once

#include "swipe_path.h"

#include <lvgl.h>

class SwipeBubble {
public:
    SwipeBubble() = default;
    ~SwipeBubble();
    SwipeBubble(const SwipeBubble &) = delete;
    SwipeBubble &operator=(const SwipeBubble &) = delete;

    void prepare(lv_display_t *display, SwipeFrom from);    /* hidden until the swipe has begun */
    void show(lv_display_t *display, int32_t finger_y, const SwipeProgress &progress);
    /* Both fade it out: where it is, or back over the edge. Nothing when there is none. */
    void leave_accepted();
    void leave_cancelled();

private:
    void leave_to(int32_t x);
    void place(lv_display_t *display, int32_t finger_y, int32_t progress);

    lv_obj_t *bubble_ = nullptr, *arrow_ = nullptr;
    SwipeFrom from_ = SwipeFrom::LeftEdge;
};
