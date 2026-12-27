/**
 * @file  digit_cells.h
 * @brief Digits that do not jitter. The fonts have digits of different widths, so a centred "00:01" and "00:11" would
 *        shift the whole line as it counts; here each digit has a cell as wide as the widest one.
 */
#pragma once

#include <lvgl.h>

/* How it looks. The colour is that of every digit. */
struct DigitLook {
    const lv_font_t *font;
    lv_color_t color;
};

/* "MM:SS", and "H:MM:SS" from an hour on. */
class TimeCells {
public:
    static constexpr uint32_t MOST_S = 99 * 3600 + 59 * 60 + 59;

    /* Shows 00:00. Returns the box with the cells, to place it; show() must not be called once that is gone. */
    lv_obj_t *build(lv_obj_t *parent, const DigitLook &look);
    /* More than MOST_S is shown as that. */
    void show(uint32_t seconds);

private:
    enum { H10, H1, COLON_1, M10, M1, COLON_2, S10, S1, CELLS };

    lv_obj_t *cells_[CELLS] = {};
};

/* ".00": the hundredths beside a TimeCells with a bigger font. */
class HundredthCells {
public:
    lv_obj_t *build(lv_obj_t *parent, const DigitLook &look);
    void show(uint32_t milliseconds);

private:
    lv_obj_t *tens_ = nullptr;
    lv_obj_t *ones_ = nullptr;
};
