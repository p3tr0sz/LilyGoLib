#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  elapsed_time_test.cpp
 * @brief Host tests for ElapsedTime: the clock wrapping around and jumping back.
 */
#include "tools/host_test.h"

#include "core/time/elapsed_time.h"

TEST(elapsed_time_counts_across_the_clock_wrapping_around)
{
    ElapsedTime time;
    time.start(UINT32_MAX - 99);
    EXPECT_EQ(time.elapsed(UINT32_MAX - 99), 0u);
    EXPECT_EQ(time.elapsed(UINT32_MAX), 99u);
    EXPECT_EQ(time.elapsed(0), 100u);
    EXPECT_EQ(time.elapsed(400), 500u);
}

TEST(elapsed_time_starts_again_when_the_clock_jumps_back)
{
    ElapsedTime time;
    time.start(100000);
    EXPECT_EQ(time.elapsed(99999), 0u);
    EXPECT_EQ(time.elapsed(100099), 100u);
}

TEST(elapsed_time_counts_24_days_and_takes_more_for_a_jump_back)
{
    ElapsedTime time;
    time.start(7);
    EXPECT_EQ(time.elapsed(7u + INT32_MAX), static_cast<uint32_t>(INT32_MAX));
    EXPECT_EQ(time.elapsed(8u + INT32_MAX), 0u);
}

#endif /* LIFECYCLE_HOST_TEST */
