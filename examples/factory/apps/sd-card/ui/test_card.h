/**
 * @file  test_card.h
 * @brief The card "Speed Test" with the last result and the button that starts a test. Only there while a card is mounted.
 */
#pragma once

#include "apps/sd-card/application/card_work.h"
#include "ui_kit/progress_row.h"
#include "value_rows.h"

namespace sd_card {

class TestCard {
public:
    void build(lv_obj_t *page, const TapHandler &on_test_or_stop);
    void show(const CardWork &work);

private:
    lv_obj_t *card_ = nullptr;
    lv_obj_t *written_ = nullptr, *read_ = nullptr;     /* rows. Not before a test measured something: they move the button */
    ProgressRow status_;
    lv_obj_t *button_ = nullptr;                        /* a row */
};

}   // namespace sd_card
