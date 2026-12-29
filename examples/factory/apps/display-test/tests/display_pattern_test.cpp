/**
 * @file  display_pattern_test.cpp
 * @brief Every picture on every size of display, point by point: no gap, nothing outside, and the colors of the list.
 */
#include "expected_picture.h"
#include "tools/host_test.h"

#include <stdio.h>
#include <string>
#include <vector>

using namespace display_test;

namespace {

struct Painted {
    std::vector<uint32_t> colors;
    std::vector<int> times;             /* that a rectangle was drawn there */
    bool is_inside = true;
};

Painted paint(int index, PictureSize size)
{
    const DisplayPattern &pattern = pattern_at(index);
    const size_t points = static_cast<size_t>(size.width) * size.height;
    Painted painted = { std::vector<uint32_t>(points, pattern.background), std::vector<int>(points), true };
    for (int i = 0; i < pattern.rectangle_count(size); i++) {
        const ColoredRectangle part = pattern.rectangle(size, i);
        if (part.x < 0 || part.y < 0 || part.width < 1 || part.height < 1 || part.x + part.width > size.width
            || part.y + part.height > size.height) {
            painted.is_inside = false;
            continue;
        }
        for (int y = part.y; y < part.y + part.height; y++) {
            for (int x = part.x; x < part.x + part.width; x++) {
                painted.colors[y * size.width + x] = part.color;
                painted.times[y * size.width + x]++;
            }
        }
    }
    return painted;
}

bool is_as_expected(int index, PictureSize size, const Painted &painted)
{
    for (int y = 0; y < size.height; y++) {
        for (int x = 0; x < size.width; x++) {
            const uint32_t color = painted.colors[y * size.width + x], expected = expected_color(index, size, x, y);
            if (color == expected) continue;
            printf("       %s, %d x %d, at %d,%d: %06X, not %06X\n", pattern_at(index).name, size.width, size.height, x, y,
                   unsigned(color), unsigned(expected));
            return false;
        }
    }
    return true;
}

}   // namespace

TEST(display_patterns_have_their_order)
{
    std::string names;
    for (int i = 0; i < PATTERN_COUNT; i++) names += std::string(pattern_at(i).name) + ";";
    EXPECT_EQ(names, "Black;White;Red;Green;Blue;Cyan;Magenta;Yellow;Gray 50%;RGB Bars;Gray Steps;Grid;Checker;");
}

TEST(display_patterns_go_round_both_ways)
{
    EXPECT_EQ(pattern_after(0, 1), 1);
    EXPECT_EQ(pattern_after(12, 1), 0);
    EXPECT_EQ(pattern_after(0, -1), 12);
    EXPECT_EQ(pattern_after(5, 0), 5);
    EXPECT_EQ(pattern_after(11, 4), 2);
    EXPECT_EQ(pattern_after(1, -30), 10);
}

TEST(display_patterns_are_right_at_every_point_of_every_screen)
{
    for (const PictureSize size : SCREENS) {
        for (int i = 0; i < PATTERN_COUNT; i++) {
            const Painted painted = paint(i, size);
            EXPECT_TRUE(painted.is_inside);
            EXPECT_TRUE(is_as_expected(i, size, painted));
        }
    }
}

/* A gap would show the background, which is black as some of the parts are. */
TEST(display_patterns_that_fill_the_screen_draw_every_point_once)
{
    for (const PictureSize size : SCREENS) {
        for (const int index : { BARS, GREY_STEPS, CHECKER }) {
            const Painted painted = paint(index, size);
            bool is_once = true;
            for (const int times : painted.times) is_once = is_once && times == 1;
            EXPECT_TRUE(is_once);
        }
    }
}

TEST(display_patterns_go_from_black_to_white_in_the_grey_steps)
{
    const DisplayPattern &steps = pattern_at(GREY_STEPS);
    EXPECT_EQ(steps.rectangle({ 410, 502 }, 0).color, 0x000000u);
    EXPECT_EQ(steps.rectangle({ 410, 502 }, 15).color, 0xFFFFFFu);
}
