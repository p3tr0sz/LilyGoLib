/**
 * @file  lap_list.h
 * @brief The card with how long each lap took, the newest on top. It is hidden while there is none.
 */
#pragma once

#include "services/clock/clock.h"

#include <lvgl.h>

namespace stopwatch {

class LapList {
public:
    /* With the laps there are already. Throws std::bad_alloc when there is no memory for all of them. */
    void build(lv_obj_t *page, const LapStopwatch &stopwatch);
    /* Takes a lap and shows it, or neither: the person is told then that there is no memory. */
    void take_lap(LapStopwatch &stopwatch);
    void clear();

private:
    void add_row(const LapStopwatch &stopwatch, size_t lap);

    lv_obj_t *card_ = nullptr;
};

}   // namespace stopwatch
