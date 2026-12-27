/**
 * @file  running_time.h
 * @brief The big time: "12:34" with small hundredths beside it, and from 100 hours on, which the digits have no cells
 *        for, small hours in front: "100 h 12:34".
 */
#pragma once

#include "ui_kit/digit_cells.h"

namespace stopwatch {

class RunningTime {
public:
    void build(lv_obj_t *row);
    void show(uint64_t milliseconds);

private:
    lv_obj_t *many_hours_ = nullptr;        /* empty below 100 */
    TimeCells time_;
    HundredthCells hundredths_;
};

}   // namespace stopwatch
