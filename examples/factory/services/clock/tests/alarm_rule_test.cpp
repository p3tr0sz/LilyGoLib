#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarm_rule_test.cpp
 * @brief Host tests for the minute an alarm rings in next.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

LocalMinute at(int year, int month, int day, int hour, int minute)
{
    return minute_of(second_of({ year, month, day, hour, minute, 0 }));
}

}   // namespace

TEST(alarm_rings_today_or_tomorrow_when_it_has_no_days)
{
    const LocalMinute now = at(2026, 12, 26, 7, 0);
    EXPECT_EQ(next_ring(once(7, 1), now), at(2026, 12, 26, 7, 1));
    EXPECT_EQ(next_ring(once(7, 0), now), at(2026, 12, 27, 7, 0));
    EXPECT_EQ(next_ring(once(6, 59), now), at(2026, 12, 27, 6, 59));
    EXPECT_EQ(next_ring(once(0, 0), now), at(2026, 12, 27, 0, 0));
}

TEST(alarm_rings_on_its_days_only)
{
    const LocalMinute saturday = at(2026, 12, 26, 7, 0);
    EXPECT_EQ(next_ring(on_days(SATURDAYS, 7, 1), saturday), at(2026, 12, 26, 7, 1));
    EXPECT_EQ(next_ring(on_days(SATURDAYS, 7, 0), saturday), at(2027, 1, 2, 7, 0));
    EXPECT_EQ(next_ring(on_days(MONDAYS, 6, 0), saturday), at(2026, 12, 28, 6, 0));
    EXPECT_EQ(next_ring(on_days(MONDAYS | SUNDAYS, 6, 0), saturday), at(2026, 12, 27, 6, 0));
}

TEST(alarm_rings_after_the_end_of_a_month_and_of_a_year)
{
    EXPECT_EQ(next_ring(once(6, 0), at(2026, 12, 31, 22, 0)), at(2027, 1, 1, 6, 0));
    EXPECT_EQ(next_ring(once(6, 0), at(2027, 2, 28, 22, 0)), at(2027, 3, 1, 6, 0));
    EXPECT_EQ(next_ring(once(6, 0), at(2028, 2, 28, 22, 0)), at(2028, 2, 29, 6, 0));
}

TEST(alarm_that_is_off_or_damaged_never_rings)
{
    const LocalMinute now = at(2026, 12, 26, 7, 0);
    EXPECT_FALSE(next_ring({ 7, 1, 0, false }, now).has_value());
    EXPECT_FALSE(next_ring(once(24, 0), now).has_value());
    EXPECT_FALSE(next_ring(once(7, 60), now).has_value());
    EXPECT_EQ(next_ring(on_days(0x80, 7, 1), now), at(2026, 12, 26, 7, 1));     /* no such day: as without days */
}
#endif /* LIFECYCLE_HOST_TEST */
