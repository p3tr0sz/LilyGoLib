/**
 * @file  card_sizes.h
 * @brief The measures of cards and their rows, for the parts of ui_kit/ that make them: large for a finger on the watch.
 */
#pragma once

#include "screen_size.h"

#include <cstdint>

struct CardSizes {
    int32_t side_padding;           /* from the edge of the card to its title, icons, values and lines */
};

constexpr CardSizes UI_WATCH_CARD{ 16 }, UI_SMALL_CARD{ 12 };

inline const CardSizes &ui_card_sizes() { return ui_is_small_screen() ? UI_SMALL_CARD : UI_WATCH_CARD; }
