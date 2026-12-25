#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  uptime_test.cpp
 * @brief Host tests for Uptime: whole seconds, a long sleep, the clock wrapping around and jumping back.
 */
#include "tools/host_test.h"

#include "core/memory/uptime.h"

TEST(uptime_is_the_clock_in_whole_seconds)
{
    Uptime uptime;
    EXPECT_EQ(uptime.seconds(), 0u);
    EXPECT_EQ(uptime.seconds(999), 0u);
    EXPECT_EQ(uptime.seconds(1000), 1u);
    EXPECT_EQ(uptime.seconds(), 1u);
}

TEST(uptime_loses_nothing_when_it_is_read_all_the_time)
{
    Uptime uptime;
    for (uint32_t ms = 0; ms <= 100000; ms += 7) uptime.seconds(ms);
    EXPECT_EQ(uptime.seconds(100000), 100u);
}

TEST(uptime_counts_a_night_of_sleep)
{
    Uptime uptime;
    uptime.seconds(60000);
    EXPECT_EQ(uptime.seconds(60000 + 8 * 3600 * 1000), 60u + 8 * 3600);
}

TEST(uptime_goes_on_when_the_clock_wraps_around)
{
    Uptime uptime;
    const uint32_t day_ms = 24 * 3600 * 1000;
    for (uint32_t day = 0; day <= 100; day++) uptime.seconds(day * day_ms);      /* twice round */
    EXPECT_EQ(uptime.seconds(), 100u * 24 * 3600);
}

TEST(uptime_stands_still_when_the_clock_jumps_back)
{
    Uptime uptime;
    uptime.seconds(100000);
    EXPECT_EQ(uptime.seconds(40000), 100u);
    EXPECT_EQ(uptime.seconds(41000), 101u);
}

#endif /* LIFECYCLE_HOST_TEST */
