/**
 * @file  lvgl_memory.h
 * @brief LVGL's memory in these tests, which can run out.
 */
#pragma once

#include <cstddef>

/* How many pieces of memory LVGL holds, so that a test sees what is left behind. */
size_t lvgl_blocks();

/* As long as it lives, LVGL gets no new memory but what is allowed, and memory_has_room_for() finds just that much.
 * What LVGL has it may keep, make smaller and give back; that leaves no room for anything new. One at a time. */
class LvglShortage {
public:
    LvglShortage();
    ~LvglShortage();
    LvglShortage(const LvglShortage &) = delete;
    LvglShortage &operator=(const LvglShortage &) = delete;

    /* Requests refused so far. On the watch the first one restarts the firmware. Here they are only counted, so
     * a test sees how many there are, unless LVGL itself uses the memory it did not get. */
    int refused() const;

    /* From now on there is this much for LVGL, all it holds newly at once. */
    void allow(size_t bytes);
    size_t most_held() const;           /* of that, so far */

    /* One block as large as this one is refused, after `before` others: a widget like it, in the middle of a build that had
     * asked for its room and got it. Ask right before the build: what draws the display takes blocks of any size. */
    void refuse_one_like(const void *block, int before);
};
