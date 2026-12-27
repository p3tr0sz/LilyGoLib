#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  event_age_test.cpp
 * @brief Host tests for the age of an event by the sensor's clock.
 */
#include "tools/host_test.h"

#include "services/steps/event_age.h"

static constexpr uint64_t SECOND = 64000, LAST_TICK = (uint64_t(1) << 40) - 1;
static constexpr uint64_t DAY = 24 * 60 * 60 * SECOND;

TEST(event_age_is_in_whole_seconds)
{
    EXPECT_EQ(event_age_s(100 * SECOND, 100 * SECOND), 0u);
    EXPECT_EQ(event_age_s(100 * SECOND, 101 * SECOND - 1), 0u);
    EXPECT_EQ(event_age_s(100 * SECOND, 101 * SECOND), 1u);
    EXPECT_EQ(event_age_s(0, 8 * 60 * 60 * SECOND), 28800u);
}

TEST(event_age_is_right_when_the_sensors_clock_starts_again)
{
    EXPECT_EQ(event_age_s(LAST_TICK - 5 * SECOND + 1, 5 * SECOND), 10u);
}

TEST(event_that_makes_no_sense_is_of_this_moment)
{
    EXPECT_EQ(event_age_s(200 * SECOND, 100 * SECOND), 0u);     /* from later than now */
    EXPECT_EQ(event_age_s(0, 30 * DAY), 30u * 24 * 60 * 60);
    EXPECT_EQ(event_age_s(0, 30 * DAY + SECOND), 0u);
}
#endif
