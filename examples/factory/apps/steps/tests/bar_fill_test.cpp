#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  bar_fill_test.cpp
 * @brief The scale of the bars: from nothing to the highest day, whatever the numbers.
 */
#include "apps/steps/domain/bar_fill.h"
#include "tools/host_test.h"

using namespace steps;

TEST(bar_fill_is_the_share_of_the_highest_day)
{
    EXPECT_EQ(bar_fill(8000, 8000), FULL_BAR);
    EXPECT_EQ(bar_fill(4000, 8000), FULL_BAR / 2);
    EXPECT_EQ(bar_fill(2000, 8000), FULL_BAR / 4);
    EXPECT_EQ(bar_fill(0, 8000), 0);
}

TEST(bar_fill_without_any_step_is_nothing)
{
    EXPECT_EQ(bar_fill(0, 0), 0);
}

TEST(bar_fill_of_the_smallest_and_the_largest_numbers)
{
    EXPECT_EQ(bar_fill(1, 1), FULL_BAR);
    EXPECT_EQ(bar_fill(UINT32_MAX, UINT32_MAX), FULL_BAR);
    EXPECT_EQ(bar_fill(UINT32_MAX / 2, UINT32_MAX), FULL_BAR / 2 - 1);
}
#endif
