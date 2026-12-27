/**
 * @file  level_scale.h
 * @brief From where to where a level goes, how it is written, and how far a tap on plus takes it.
 */
#pragma once

#include <cstdint>

struct LevelText {
    char text[16];
};

struct LevelScale {
    int32_t min, max;

    /* The one within the scale that is closest. */
    int32_t nearest(int64_t value) const;
    /* About 20 taps go from one end to the other. */
    int32_t step() const;
    /* "60%" where the scale ends at 100 or 255: those are a share of full. Any other is a count or a number: "60". */
    LevelText text(int32_t value) const;
};
