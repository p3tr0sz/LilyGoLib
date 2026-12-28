/**
 * @file  day_bars.h
 * @brief A card with a row for each of the last seven days: its name, a bar, its steps. Today is the last, with white words.
 */
#pragma once

#include "services/steps/steps.h"

#include <lvgl.h>

#include <array>

namespace steps {

class DayBars {
public:
    void build(lv_obj_t *page);
    void show(const LastDays &days);        /* "--" and an empty bar for a day on which nobody counted */
    lv_obj_t *widget() const { return card_; }

private:
    struct Row {
        lv_obj_t *name, *bar, *steps;
    };
    static Row add_row(lv_obj_t *card);

    lv_obj_t *card_ = nullptr;
    std::array<Row, LastDays::COUNT> rows_ = {};
};

}   // namespace steps
