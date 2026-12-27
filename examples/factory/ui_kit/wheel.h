/**
 * @file  wheel.h
 * @brief A wheel to pick a number or a word with a finger, as for an hour or a month. For a page of them see wheel_page.h.
 */
#pragma once

#include <lvgl.h>

#include <cstdint>
#include <string>

enum class WheelEnds {
    Joined,     /* after the last comes the first */
    Apart,
};

/* What is on a wheel and what it shows first. Its value is the number, or for words the place in the list, from 0. */
struct Wheel {
    const char *words;          /* one in each line; nullptr: `count` numbers of at least two digits, from `first` on */
    int32_t first, count;
    int32_t value;              /* one that is not on the wheel shows the nearest */
    int32_t width;              /* on the watch; a small screen gets less */
    WheelEnds ends;

    static constexpr Wheel of_numbers(int32_t first, int32_t count, int32_t value, int32_t width,
                                      WheelEnds ends = WheelEnds::Joined)
    {
        return { nullptr, first, count, value, width, ends };
    }
    static constexpr Wheel of_words(const char *words, int32_t value, int32_t width, WheelEnds ends = WheelEnds::Joined)
    {
        return { words, 0, 0, value, width, ends };
    }
};

/* "00\n01\n02" */
std::string ui_wheel_numbers(int32_t first, int32_t count);

/* A drag turns it, and so does an encoder after a press. Both throw std::bad_alloc. The words are copied. */
lv_obj_t *ui_create_wheel(lv_obj_t *row, const Wheel &wheel);
int32_t ui_wheel_value(const lv_obj_t *wheel);

/* For the wheels of one page, below ui_spread_page() (spread_page.h). */
lv_obj_t *ui_create_wheel_row(lv_obj_t *content);
/* Between hours and minutes. */
lv_obj_t *ui_create_wheel_colon(lv_obj_t *row);
