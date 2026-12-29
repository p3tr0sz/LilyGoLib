/**
 * @file  expected_picture.h
 * @brief What color each point of a test picture has, worked out from the point and not from a list of rectangles.
 */
#pragma once

#include "apps/display-test/domain/display_pattern.h"

#include <cstdint>
#include <initializer_list>

namespace display_test {

/* Of every board with a display: Ultra as it is held and on its side, pager, S3, T-Deck. */
inline constexpr std::initializer_list<PictureSize> SCREENS = { { 410, 502 }, { 502, 410 }, { 480, 222 }, { 240, 240 }, { 320, 240 } };

enum Pattern { BLACK, WHITE, RED, GREEN, BLUE, CYAN, MAGENTA, YELLOW, GREY, BARS, GREY_STEPS, GRID, CHECKER };

/* Which of `count` columns has this point, when column i begins at width * i / count. */
inline int column_of(int x, int width, int count)
{
    int column = count - 1;
    while (width * column / count > x) column--;
    return column;
}

inline uint32_t expected_color(int pattern, PictureSize size, int x, int y)
{
    static constexpr uint32_t FULL[] = { 0x000000, 0xFFFFFF, 0xFF0000, 0x00FF00, 0x0000FF, 0x00FFFF, 0xFF00FF, 0xFFFF00, 0x808080 };
    static constexpr uint32_t BAR[] = { 0xFFFFFF, 0xFFFF00, 0x00FFFF, 0x00FF00, 0xFF00FF, 0xFF0000, 0x0000FF, 0x000000 };
    const bool is_wide = size.width > size.height;
    if (pattern < BARS) return FULL[pattern];
    if (pattern == BARS) return BAR[column_of(x, size.width, 8)];
    if (pattern == GREY_STEPS) return column_of(x, size.width, 16) * 0x111111u;
    if (pattern == CHECKER) {
        const int cell = is_wide ? 44 : 36;
        return (x / cell + y / cell) % 2 ? 0xFFFFFF : 0x000000;
    }
    const int bright = is_wide ? 64 : 48;
    for (const int at : { y, x }) {             /* the line across lies on the upright one */
        if (at % bright == 0) return 0xFFFFFF;
        if (at % (bright / 2) == 0) return 0x334155;
    }
    return 0x000000;
}

}   // namespace display_test
