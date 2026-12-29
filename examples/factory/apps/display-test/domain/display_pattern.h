/**
 * @file  display_pattern.h
 * @brief The test pictures: one colour each, or a colour with rectangles on it. They fit a screen of any size.
 */
#pragma once

#include <cstdint>

namespace display_test {

struct PictureSize {
    int width, height;
};

struct ColoredRectangle {
    int x, y, width, height;
    uint32_t color;                 /* 0xRRGGBB */
};

struct DisplayPattern {
    const char *name;
    uint32_t background;
    /* To be drawn from 0 up: a later one may lie on an earlier one. All of them are inside the picture. */
    int (*rectangle_count)(PictureSize picture);
    ColoredRectangle (*rectangle)(PictureSize picture, int index);
};

constexpr int PATTERN_COUNT = 13;

/* index: 0 to PATTERN_COUNT - 1. */
const DisplayPattern &pattern_at(int index);

/* The pattern `steps` further, or back when it is negative: after the last one comes the first. */
int pattern_after(int index, int steps);

}   // namespace display_test
