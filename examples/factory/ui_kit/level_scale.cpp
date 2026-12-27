#include "level_scale.h"

#include <cstdio>

static constexpr int64_t TAPS_ACROSS = 20;

int32_t LevelScale::nearest(int64_t value) const
{
    if (value > max) value = max;
    if (value < min) value = min;
    return static_cast<int32_t>(value);
}

int32_t LevelScale::step() const
{
    const int64_t step = (static_cast<int64_t>(max) - min + TAPS_ACROSS / 2) / TAPS_ACROSS;
    return step < 1 ? 1 : static_cast<int32_t>(step);
}

LevelText LevelScale::text(int32_t value) const
{
    LevelText written;
    const bool is_share = min >= 0 && (max == 100 || max == 255);
    const int shown = is_share ? (value * 100 + max / 2) / max : value;
    snprintf(written.text, sizeof(written.text), is_share ? "%d%%" : "%d", shown);
    return written;
}
