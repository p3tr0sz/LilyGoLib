#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  saved_minute_test.cpp
 * @brief Host tests for which minutes from settings.json can be true.
 */
#include "tools/host_test.h"

#include "services/clock/saved_minute.h"

namespace {

LocalMinute minute(int year, int month, int day, int hour = 0, int minutes = 0)
{
    return minute_of(second_of({ year, month, day, hour, minutes, 0 }));
}

const LocalMinute NOW = minute(2026, 12, 26, 7, 0);

}   // namespace

TEST(time_is_known_from_2024_to_2099)
{
    EXPECT_FALSE(is_known(INT32_MIN));
    EXPECT_FALSE(is_known(-1));
    EXPECT_FALSE(is_known(0));
    EXPECT_FALSE(is_known(minute(2000, 1, 1)));
    EXPECT_FALSE(is_known(minute(2023, 12, 31, 23, 59)));
    EXPECT_TRUE(is_known(minute(2024, 1, 1)));
    EXPECT_TRUE(is_known(minute(2099, 12, 31, 23, 59)));
    EXPECT_FALSE(is_known(minute(2099, 12, 31, 23, 59) + 1));
    EXPECT_FALSE(is_known(INT32_MAX));
}

TEST(saved_minute_counts_from_a_year_ago_to_two_minutes_ahead)
{
    EXPECT_FALSE(still_counts(std::nullopt, NOW));
    EXPECT_TRUE(still_counts(NOW, NOW));
    EXPECT_TRUE(still_counts(NOW + 2, NOW));
    EXPECT_FALSE(still_counts(NOW + 3, NOW));
    EXPECT_TRUE(still_counts(NOW - 366 * MINUTES_A_DAY, NOW));
    EXPECT_FALSE(still_counts(NOW - 366 * MINUTES_A_DAY - 1, NOW));
}

TEST(saved_minute_does_not_count_when_it_or_the_clock_is_nonsense)
{
    for (const LocalMinute saved : { INT32_MIN, -1, 0, minute(2000, 1, 1), INT32_MAX }) EXPECT_FALSE(still_counts(saved, NOW));
    EXPECT_FALSE(still_counts(minute(2000, 1, 1), minute(2000, 1, 1, 7)));
    EXPECT_FALSE(still_counts(minute(2024, 1, 1), minute(2024, 1, 1) - 1));
}

TEST(saved_minute_may_count_later_when_it_is_up_to_a_day_ahead)
{
    EXPECT_FALSE(may_count_later(std::nullopt, NOW));
    EXPECT_FALSE(may_count_later(NOW, NOW));
    EXPECT_TRUE(may_count_later(NOW + 1, NOW));
    EXPECT_TRUE(may_count_later(NOW + MINUTES_A_DAY, NOW));
    EXPECT_FALSE(may_count_later(NOW + MINUTES_A_DAY + 1, NOW));
    EXPECT_FALSE(may_count_later(minute(2000, 1, 1, 7), minute(2000, 1, 1)));
    EXPECT_FALSE(may_count_later(minute(2024, 1, 1), minute(2024, 1, 1) - 1));
    EXPECT_FALSE(may_count_later(minute(2099, 12, 31, 23, 59) + 1, minute(2099, 12, 31, 23, 59)));
}
#endif /* LIFECYCLE_HOST_TEST */
