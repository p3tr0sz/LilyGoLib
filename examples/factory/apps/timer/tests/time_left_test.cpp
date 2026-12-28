#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  time_left_test.cpp
 * @brief The seconds and the ring at the ends of a second and of the whole time.
 */
#include "apps/timer/domain/time_left.h"
#include "tools/host_test.h"

using namespace timer;

TEST(time_left_is_rounded_up_to_whole_seconds)
{
    EXPECT_EQ(shown_seconds(60000), 60u);
    EXPECT_EQ(shown_seconds(59001), 60u);
    EXPECT_EQ(shown_seconds(59000), 59u);
    EXPECT_EQ(shown_seconds(1), 1u);
    EXPECT_EQ(shown_seconds(0), 0u);
    EXPECT_EQ(shown_seconds(UINT32_MAX), 4294968u);
}

TEST(ring_is_full_at_the_start_and_empty_at_the_end)
{
    EXPECT_EQ(thousandths_left(60000, 60), 1000u);
    EXPECT_EQ(thousandths_left(30000, 60), 500u);
    EXPECT_EQ(thousandths_left(59, 60), 0u);
    EXPECT_EQ(thousandths_left(0, 60), 0u);
    EXPECT_EQ(thousandths_left(86399000, 86399), 1000u);
    EXPECT_EQ(thousandths_left(1000, 1), 1000u);
}

TEST(ring_of_a_timer_that_was_never_started_is_empty)
{
    EXPECT_EQ(thousandths_left(0, 0), 0u);
}
#endif /* LIFECYCLE_HOST_TEST */
