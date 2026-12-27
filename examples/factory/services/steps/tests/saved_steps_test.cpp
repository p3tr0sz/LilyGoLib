#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  saved_steps_test.cpp
 * @brief Host tests for when the count is written, and what a restart finds.
 */
#include "tools/host_test.h"

#include "fake_step_parts.h"

TEST(steps_are_written_after_ten_steps_and_at_most_twice_a_minute)
{
    WalkingWatch watch;
    watch.start();
    watch.steps.today();
    watch.steps.poll();
    EXPECT_EQ(watch.store.times_tried, 1);                  /* the new day */
    watch.wait(30);
    watch.part.walk(9);
    watch.steps.poll();
    EXPECT_EQ(watch.store.times_tried, 1);
    watch.part.walk(1);
    watch.steps.poll();
    EXPECT_EQ(watch.store.times_tried, 2);
    EXPECT_EQ(watch.store.saved.today->steps, 10u);
    watch.part.walk(100);
    watch.wait(29);
    EXPECT_EQ(watch.store.times_tried, 2);
    watch.wait(1);
    EXPECT_EQ(watch.store.times_tried, 3);
    EXPECT_EQ(watch.store.saved.today->steps, 110u);
}

TEST(steps_go_on_after_a_restart)
{
    KeptDays left;
    {
        WalkingWatch watch;
        watch.start();
        watch.part.walk(5000);
        EXPECT_TRUE(watch.steps.save_now());
        left = watch.store.saved;
    }
    for (const bool is_next_day : { false, true }) {
        WalkingWatch watch;
        watch.store.saved = left;
        if (is_next_day) watch.set_clock(MONDAY + 60);
        watch.start();
        watch.part.walk(4);                                 /* the sensor starts at 0 with the watch */
        EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(is_next_day ? 4 : 5004));
    }
}

TEST(steps_restart_after_the_clock_was_set_back_finds_both_days)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(5000);
    watch.set_clock(MONDAY + 60);
    watch.part.walk(30);
    watch.steps.save_now();

    WalkingWatch again;
    again.store.saved = watch.store.saved;
    again.start();
    EXPECT_EQ(again.steps.today(), std::optional<uint32_t>(5000));
    again.set_clock(MONDAY + 60);
    EXPECT_EQ(again.steps.today(), std::optional<uint32_t>(30));
}

TEST(steps_save_now_writes_the_last_step_but_nothing_twice)
{
    WalkingWatch watch;
    watch.start();
    EXPECT_TRUE(watch.steps.save_now());                    /* nothing to write yet */
    EXPECT_EQ(watch.store.times_tried, 0);
    watch.part.walk(1);
    EXPECT_TRUE(watch.steps.save_now());
    EXPECT_TRUE(watch.steps.save_now());
    EXPECT_EQ(watch.store.times_tried, 1);
    EXPECT_EQ(watch.store.saved.today->steps, 1u);
}

TEST(steps_that_could_not_be_written_are_tried_again_after_half_a_minute)
{
    WalkingWatch watch;
    watch.start();
    watch.store.is_writable = false;
    watch.part.walk(50);
    watch.steps.poll();
    EXPECT_FALSE(watch.steps.save_now());
    EXPECT_EQ(watch.store.times_tried, 2);
    watch.store.is_writable = true;
    watch.wait(29);
    EXPECT_EQ(watch.store.times_tried, 2);
    watch.wait(1);
    EXPECT_EQ(watch.store.saved.today->steps, 50u);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(50));
}
#endif
