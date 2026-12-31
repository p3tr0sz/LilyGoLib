/**
 * @file  swipe_path.h
 * @brief Where a back swipe may begin, and how far it has come.
 */
#pragma once

#include <lvgl.h>

#include <optional>

/* From which edge the finger swipes; its number is the direction of the finger. */
enum class SwipeFrom : int8_t { LeftEdge = 1, RightEdge = -1 };

/* How far a swipe has come. */
struct SwipeProgress {
    int32_t inward, vertical;       /* px from where the finger came down */
    int32_t outward;                /* the other way: one of it and inward is 0 */
    int32_t of_256;                 /* 256: far enough to go back */
    bool goes_back;                 /* when the finger is lifted now */
};

class SwipePath {
public:
    /* The finger has come down on `touched`, a widget on `root`. On the watch a swipe begins anywhere but on what is dragged
     * sideways itself, and goes to the right; on a small screen it begins at either edge. Nothing: this touch is none. */
    static std::optional<SwipePath> begin(lv_indev_t *finger, lv_obj_t *root, lv_obj_t *touched);

    SwipeFrom from() const { return from_; }
    SwipeProgress progress_at(lv_point_t point) const;
    uint32_t took_ms() const { return lv_tick_elaps(began_at_); }

private:
    SwipePath(lv_indev_t *finger, lv_point_t start, SwipeFrom from);

    SwipeFrom from_;
    lv_point_t start_;
    uint32_t began_at_;
    int32_t far_enough_;
};
