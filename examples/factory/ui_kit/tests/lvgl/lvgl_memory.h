/**
 * @file  lvgl_memory.h
 * @brief LVGL's memory in these tests, which can run out.
 */
#pragma once

/* As long as it lives, LVGL gets no new memory. What it has it may keep, make smaller and give back. */
class LvglShortage {
public:
    LvglShortage();
    ~LvglShortage();
    LvglShortage(const LvglShortage &) = delete;
    LvglShortage &operator=(const LvglShortage &) = delete;

    /* Requests refused so far. On the watch the first one restarts the firmware. Here they are only counted, so
     * a test sees how many there are, unless LVGL itself uses the memory it did not get. */
    int refused() const;
};
