/**
 * @file  card_sizes.h
 * @brief The measures of cards and their rows, for the parts of ui_kit/ that make them: large for a finger on the watch.
 */
#pragma once

#include "screen_size.h"

#include <cstdint>

struct CardSizes {
    int32_t side_padding;           /* from the edge of the card to its title, icons, values and lines */
    int32_t below_title;            /* of the card */
    int32_t row_height;             /* of a row with one line; 0: as high as what is in it */
    int32_t column_gap, line_gap;   /* in a row */
    int32_t switch_width, switch_height;
};

/* 88 px: 82 (44 pt) is the comfortable target for a finger (watch-ux-guidelines.md 3.1). */
constexpr CardSizes UI_WATCH_CARD{ 16, 4, 88, 12, 12, 64, 36 }, UI_SMALL_CARD{ 12, 8, 0, 8, 6, 44, 24 };

inline const CardSizes &ui_card_sizes() { return ui_is_small_screen() ? UI_SMALL_CARD : UI_WATCH_CARD; }

struct RowPadding {
    int32_t above, below;
};

/* Around what is in a row, so that it is as high as the others: to the pixel, also around an odd height. */
inline RowPadding ui_row_padding(int32_t content_height)
{
    const int32_t spare = ui_card_sizes().row_height - content_height;
    return spare > 16 ? RowPadding{ spare / 2, spare - spare / 2 } : RowPadding{ 8, 8 };
}
