#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  day_name_test.cpp
 * @brief The name of a day against those of the calendar.
 */
#include "apps/steps/domain/day_name.h"
#include "tools/host_test.h"

using namespace steps;

TEST(day_name_is_that_of_the_calendar)
{
    EXPECT_STREQ(short_day_name(0), "Thu");         /* 1970-01-01 */
    EXPECT_STREQ(short_day_name(19782), "Thu");     /* 2024-02-29 */
    EXPECT_STREQ(short_day_name(20450), "Sun");     /* 2025-12-28 */
    EXPECT_STREQ(short_day_name(20451), "Mon");
}

TEST(day_name_goes_round_the_week)
{
    const char *const week[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
    for (int32_t i = 0; i < 21; i++) EXPECT_STREQ(short_day_name(20451 + i), week[i % 7]);
}

/* The first week of 1970 has days before it. */
TEST(day_name_before_1970)
{
    EXPECT_STREQ(short_day_name(-1), "Wed");
    EXPECT_STREQ(short_day_name(-7), "Thu");
}
#endif
