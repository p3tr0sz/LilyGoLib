/**
 * @file  status_card.h
 * @brief The card "Card Status": whether an SD card is in and mounted, what is known of it, and the button that mounts it.
 */
#pragma once

#include "apps/sd-card/application/card_work.h"
#include "ui_kit/progress_row.h"
#include "value_rows.h"

namespace sd_card {

class StatusCard {
public:
    void build(lv_obj_t *page, const TapHandler &on_mount_or_stop);
    void show(const CardWork &work);
    lv_obj_t *state_row() const { return state_row_; }

private:
    void show_state(const CardWork &work);
    void show_details(const CardWork &work);
    void show_button(const CardWork &work);

    ProgressRow state_;
    lv_obj_t *state_row_ = nullptr;
    lv_obj_t *size_ = nullptr, *free_ = nullptr, *format_ = nullptr, *bus_speed_ = nullptr;     /* rows */
    lv_obj_t *button_ = nullptr;                                                                /* as well */
};

}   // namespace sd_card
