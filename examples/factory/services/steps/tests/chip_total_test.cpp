#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  chip_total_test.cpp
 * @brief Host tests for how many of the sensor's steps are new.
 */
#include "tools/host_test.h"

#include "services/steps/chip_total.h"

TEST(chip_total_counts_from_the_start_of_the_watch)
{
    ChipTotal total;
    EXPECT_EQ(total.new_steps(12), 12u);                    /* the first report is not lost */
    EXPECT_EQ(total.new_steps(12), 0u);
    EXPECT_EQ(total.new_steps(20), 8u);
}

TEST(chip_total_that_starts_again_counts_from_zero)
{
    ChipTotal total;
    total.new_steps(5000);
    EXPECT_EQ(total.new_steps(3), 3u);
    EXPECT_EQ(total.new_steps(10), 7u);
}

TEST(chip_total_after_a_time_in_which_nobody_asked_is_not_new)
{
    ChipTotal total;
    total.new_steps(100);
    total.forget();
    EXPECT_EQ(total.new_steps(900), 0u);
    EXPECT_EQ(total.new_steps(901), 1u);
}

TEST(chip_total_ignores_a_number_that_nobody_walks)
{
    ChipTotal total;
    total.new_steps(100);
    EXPECT_EQ(total.new_steps(UINT32_MAX), 0u);
    EXPECT_EQ(total.new_steps(101), 1u);                    /* as if it had not been there */
    EXPECT_EQ(total.new_steps(101 + ChipTotal::MOST_AT_ONCE), ChipTotal::MOST_AT_ONCE);
}
#endif
