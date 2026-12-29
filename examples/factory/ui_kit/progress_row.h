/**
 * @file  progress_row.h
 * @brief A row of a card for something that takes its time, "Card  Mounting 4 MHz", with a bar while it lasts.
 */
#pragma once

#include <lvgl.h>

#include <cstdint>

/* A member of the screen that has the card: what it shows, it writes into the row, so not after the row is gone. The bar
 * lies in the row below its text and takes no room: nothing on the page moves when it comes and goes. */
class ProgressRow {
public:
    ProgressRow() = default;
    ProgressRow(const ProgressRow &) = delete;
    ProgressRow &operator=(const ProgressRow &) = delete;

    /* Below the rows of `card`, without a bar; returns the row. icon: an LV_SYMBOL_..., or nullptr. Throws std::bad_alloc. */
    lv_obj_t *build(lv_obj_t *card, const char *icon, const char *title, const char *text);

    void show(const char *text);                            /* nothing is going on */
    void show(const char *text, int32_t percent);

private:
    lv_obj_t *text_ = nullptr, *bar_ = nullptr;
};
