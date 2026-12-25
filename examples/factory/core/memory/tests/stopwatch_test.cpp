#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  stopwatch_test.cpp
 * @brief Host tests for Stopwatch: the clock wrapping around and jumping back.
 */
#include "tools/host_test.h"

#include "core/memory/stopwatch.h"

TEST(stopwatch_counts_across_the_clock_wrapping_around)
{
    Stopwatch watch;
    watch.start(UINT32_MAX - 99);
    EXPECT_EQ(watch.elapsed(UINT32_MAX - 99), 0u);
    EXPECT_EQ(watch.elapsed(400), 500u);
}

TEST(stopwatch_starts_again_when_the_clock_jumps_back)
{
    Stopwatch watch;
    watch.start(100000);
    EXPECT_EQ(watch.elapsed(99999), 0u);
    EXPECT_EQ(watch.elapsed(100099), 100u);
}

#endif /* LIFECYCLE_HOST_TEST */
