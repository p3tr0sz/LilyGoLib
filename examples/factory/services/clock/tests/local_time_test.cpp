#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  local_time_test.cpp
 * @brief Host tests for counting days, minutes and seconds.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <ctime>

TEST(clock_counts_every_day_from_1970_to_2099_without_a_gap)
{
    LocalMinute expected = 0;
    for (int year = 1970; year <= 2099; year++) {
        for (int month = 1; month <= 12; month++) {
            for (int day = 1; is_real({ year, month, day, 0, 0, 0 }); day++) {
                if (minute_of(second_of({ year, month, day, 0, 0, 0 })) != expected) EXPECT_EQ(year * 100 + month, day);
                expected += MINUTES_A_DAY;
            }
        }
    }
    EXPECT_EQ(expected, 47482 * MINUTES_A_DAY);
}

TEST(clock_counts_as_the_computer_does)
{
    for (time_t second : { 0L, 951782399L, 951782400L, 1767225599L, 1782604799L, 4102444799L }) {
        struct tm parts = {};
        gmtime_r(&second, &parts);
        const LocalTime time = { parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
                                 parts.tm_hour, parts.tm_min, parts.tm_sec };
        EXPECT_TRUE(is_real(time));
        EXPECT_EQ(second_of(time), LocalSecond(second));
        EXPECT_EQ(weekday_of(minute_of(second)), parts.tm_wday);
        EXPECT_EQ(second_of(local_time_at(second)), LocalSecond(second));
    }
}

TEST(clock_knows_a_leap_year)
{
    EXPECT_TRUE(is_real({ 2028, 2, 29, 0, 0, 0 }));
    EXPECT_FALSE(is_real({ 2027, 2, 29, 0, 0, 0 }));
    EXPECT_TRUE(is_real({ 2000, 2, 29, 0, 0, 0 }));
}

TEST(clock_refuses_a_time_that_does_not_exist)
{
    const LocalTime nonsense[] = {
        { 2026, 0, 1, 0, 0, 0 },    { 2026, 13, 1, 0, 0, 0 },  { 2026, 1, 0, 0, 0, 0 },   { 2026, 4, 31, 0, 0, 0 },
        { 2026, 1, 1, 24, 0, 0 },   { 2026, 1, 1, -1, 0, 0 },  { 2026, 1, 1, 0, 60, 0 },  { 2026, 1, 1, 0, 0, 60 },
        { 1969, 12, 31, 0, 0, 0 },  { 2100, 1, 1, 0, 0, 0 },   { 2026, 1, 1, 0, -1, 0 },  { 2026, 1, 1, 0, 0, -1 },
        { 2026, 165, 165, 0, 0, 0 },
    };
    for (const LocalTime &time : nonsense) EXPECT_FALSE(is_real(time));
}
#endif /* LIFECYCLE_HOST_TEST */
