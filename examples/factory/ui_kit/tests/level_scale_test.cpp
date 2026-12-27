#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  level_scale_test.cpp
 * @brief Host tests for LevelScale: its ends, its steps and how a level is written.
 */
#include "tools/host_test.h"

#include "ui_kit/level_scale.h"

#include <string>

static constexpr LevelScale EFFECTS = { 1, 117 }, WHOLE = { INT32_MIN, INT32_MAX };

static std::string written(const LevelScale &scale, int32_t value) { return scale.text(value).text; }

TEST(level_outside_its_scale_is_the_end_next_to_it)
{
    EXPECT_EQ(EFFECTS.nearest(0), 1);
    EXPECT_EQ(EFFECTS.nearest(1), 1);
    EXPECT_EQ(EFFECTS.nearest(117), 117);
    EXPECT_EQ(EFFECTS.nearest(118), 117);
    EXPECT_EQ((LevelScale{ 5, 5 }).nearest(9), 5);
}

TEST(level_steps_go_from_one_end_to_the_other_in_about_20)
{
    EXPECT_EQ((LevelScale{ 0, 100 }).step(), 5);
    EXPECT_EQ((LevelScale{ 0, 255 }).step(), 13);
    EXPECT_EQ(EFFECTS.step(), 6);
}

TEST(level_step_of_a_short_scale_is_one)
{
    EXPECT_EQ((LevelScale{ 0, 29 }).step(), 1);
    EXPECT_EQ((LevelScale{ 0, 30 }).step(), 2);
    EXPECT_EQ((LevelScale{ 5, 5 }).step(), 1);
}

TEST(level_of_the_largest_scale_does_not_overflow)
{
    EXPECT_EQ(WHOLE.step(), 214748365);
    EXPECT_EQ(WHOLE.nearest(int64_t{ INT32_MAX } + WHOLE.step()), INT32_MAX);
    EXPECT_EQ(written(WHOLE, INT32_MIN), "-2147483648");
}

TEST(level_that_ends_at_100_or_255_is_a_share_of_full)
{
    EXPECT_EQ(written({ 0, 100 }, 60), "60%");
    EXPECT_EQ(written({ 5, 100 }, 5), "5%");
    EXPECT_EQ(written({ 1, 255 }, 1), "0%");
    EXPECT_EQ(written({ 1, 255 }, 128), "50%");
    EXPECT_EQ(written({ 1, 255 }, 255), "100%");
}

TEST(level_of_another_scale_is_a_number)
{
    EXPECT_EQ(written(EFFECTS, 100), "100");
    EXPECT_EQ(written({ -100, 100 }, -40), "-40");
}
#endif /* LIFECYCLE_HOST_TEST */
