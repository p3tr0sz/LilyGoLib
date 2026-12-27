#include "saved_minute.h"

bool is_known(LocalMinute minute)
{
    constexpr LocalMinute YEAR_2024 = 19723 * MINUTES_A_DAY, YEAR_2100 = 47482 * MINUTES_A_DAY;
    return minute >= YEAR_2024 && minute < YEAR_2100;
}

bool still_counts(const std::optional<LocalMinute> &saved, LocalMinute now)
{
    constexpr LocalMinute SMALL_CORRECTION = 2, A_YEAR = 366 * MINUTES_A_DAY;
    return saved && is_known(*saved) && is_known(now) && *saved <= now + SMALL_CORRECTION && now - *saved <= A_YEAR;
}

bool may_count_later(const std::optional<LocalMinute> &saved, LocalMinute now)
{
    return saved && is_known(*saved) && is_known(now) && *saved > now && *saved - now <= MINUTES_A_DAY;
}
