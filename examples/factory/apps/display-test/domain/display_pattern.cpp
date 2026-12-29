#include "display_pattern.h"

#include <algorithm>
#include <array>

namespace display_test {

static constexpr uint32_t BLACK = 0x000000, WHITE = 0xFFFFFF;

static int nothing(PictureSize) { return 0; }
static ColoredRectangle no_rectangle(PictureSize, int) { return {}; }

/* Column `index` of `count` that fill the picture: no gap, although the width can seldom be divided evenly. */
static ColoredRectangle column(PictureSize picture, int index, int count, uint32_t color)
{
    const int left = picture.width * index / count, right = picture.width * (index + 1) / count;
    return { left, 0, right - left, picture.height, color };
}

static constexpr std::array<uint32_t, 8> BAR_COLORS = {
    WHITE, 0xFFFF00, 0x00FFFF, 0x00FF00, 0xFF00FF, 0xFF0000, 0x0000FF, BLACK,
};

static int bar_count(PictureSize) { return BAR_COLORS.size(); }

static ColoredRectangle bar(PictureSize picture, int index)
{
    return column(picture, index, BAR_COLORS.size(), BAR_COLORS[index]);
}

static constexpr int GREY_STEPS = 16;

static int grey_count(PictureSize) { return GREY_STEPS; }

static ColoredRectangle grey_step(PictureSize picture, int index)
{
    const uint32_t level = 255 * index / (GREY_STEPS - 1);
    return column(picture, index, GREY_STEPS, level << 16 | level << 8 | level);
}

static bool is_wide(PictureSize picture) { return picture.width > picture.height; }

/* As many as it takes to reach the end; the last one may be cut off. */
static int pieces(int length, int piece) { return (length + piece - 1) / piece; }

/* Every second line is a bright one. */
static int between_lines(PictureSize picture) { return is_wide(picture) ? 32 : 24; }
static uint32_t line_color(int index) { return index % 2 == 0 ? WHITE : 0x334155; }

static int line_count(PictureSize picture)
{
    const int between = between_lines(picture);
    return pieces(picture.width, between) + pieces(picture.height, between);
}

/* The upright ones first: the others lie on them. */
static ColoredRectangle grid_line(PictureSize picture, int index)
{
    const int between = between_lines(picture), upright = pieces(picture.width, between);
    if (index < upright) return { index * between, 0, 1, picture.height, line_color(index) };
    const int across = index - upright;
    return { 0, across * between, picture.width, 1, line_color(across) };
}

static int cell_size(PictureSize picture) { return is_wide(picture) ? 44 : 36; }

static int cell_count(PictureSize picture)
{
    const int size = cell_size(picture);
    return pieces(picture.width, size) * pieces(picture.height, size);
}

static ColoredRectangle cell(PictureSize picture, int index)
{
    const int size = cell_size(picture), in_a_row = pieces(picture.width, size);
    const int column = index % in_a_row, row = index / in_a_row;
    const int x = column * size, y = row * size;
    return { x, y, std::min(size, picture.width - x), std::min(size, picture.height - y), (column + row) % 2 == 0 ? BLACK : WHITE };
}

static constexpr DisplayPattern only(const char *name, uint32_t color)
{
    return { name, color, nothing, no_rectangle };
}

static constexpr std::array<DisplayPattern, PATTERN_COUNT> PATTERNS = { {
    only("Black", BLACK),
    only("White", WHITE),
    only("Red", 0xFF0000),
    only("Green", 0x00FF00),
    only("Blue", 0x0000FF),
    only("Cyan", 0x00FFFF),
    only("Magenta", 0xFF00FF),
    only("Yellow", 0xFFFF00),
    only("Gray 50%", 0x808080),
    { "RGB Bars", BLACK, bar_count, bar },
    { "Gray Steps", BLACK, grey_count, grey_step },
    { "Grid", BLACK, line_count, grid_line },
    { "Checker", BLACK, cell_count, cell },
} };

const DisplayPattern &pattern_at(int index) { return PATTERNS[index]; }

int pattern_after(int index, int steps) { return ((index + steps) % PATTERN_COUNT + PATTERN_COUNT) % PATTERN_COUNT; }

}   // namespace display_test
