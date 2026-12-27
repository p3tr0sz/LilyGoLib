#include "saved_minute.h"

bool is_known(LocalMinute minute)
{
    constexpr LocalMinute YEAR_2024 = 19723 * MINUTES_A_DAY;
    return minute >= YEAR_2024;
}

bool still_counts(const std::optional<LocalMinute> &saved, LocalMinute now)
{
    constexpr LocalMinute SMALL_CORRECTION = 2;
    return saved && is_known(*saved) && is_known(now) && *saved <= now + SMALL_CORRECTION;
}
