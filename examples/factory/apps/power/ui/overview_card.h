/**
 * @file  overview_card.h
 * @brief The card above the buttons, on boards with a small screen: what switching off means here, and whether it is possible
 *        now.
 */
#pragma once

#include "services/power/power.h"

#include <lvgl.h>

namespace power {

/* Also of the first button. */
lv_color_t color_of(PowerOffKind kind);

class OverviewCard {
public:
    explicit OverviewCard(PowerOffKind kind) : kind_(kind) {}

    void build(lv_obj_t *root, const char *chip_name);      /* throws std::bad_alloc */
    void show(bool can_shut_down);

private:
    void add_texts(lv_obj_t *card);
    void add_last_line(lv_obj_t *card, const char *chip_name);

    const PowerOffKind kind_;
    lv_obj_t *status_ = nullptr;
};

}   // namespace power
