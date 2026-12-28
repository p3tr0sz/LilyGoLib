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
    EXPECT_EQ(watch.store.saved_today(), 10u);
    watch.part.walk(100);
    watch.wait(29);
    EXPECT_EQ(watch.store.times_tried, 2);
    watch.wait(1);
    EXPECT_EQ(watch.store.times_tried, 3);
    EXPECT_EQ(watch.store.saved_today(), 110u);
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

/* A week later, with a write for each new day and nothing more. */
TEST(steps_restart_finds_the_whole_week)
{
    WalkingWatch watch;
    watch.start();
    for (int day = 0; day < 7; day++) {
        watch.set_clock(SUNDAY + day * A_DAY + AN_HOUR);
        watch.steps.today();
        watch.wait(60);
        watch.part.walk(10 + day);
        watch.wait(60);
    }
    EXPECT_EQ(watch.store.times_tried, 14);
    WalkingWatch again;
    again.store.saved = watch.store.saved;
    again.start(false);
    again.set_clock(SUNDAY + 6 * A_DAY);
    const LastDays week = again.steps.last_days().value();
    for (uint32_t day = 0; day < 7; day++) EXPECT_EQ(week.steps[day], std::optional<uint32_t>(10 + day));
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
    EXPECT_EQ(watch.store.saved_today(), 1u);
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
    EXPECT_EQ(watch.store.saved_today(), 50u);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(50));
}

/* It must be in the file all the same, or a restart brings the old day back. */
TEST(steps_of_a_new_day_are_written_although_they_are_fewer)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(5000);
    watch.wait(60);
    watch.set_clock(MONDAY + 60);
    watch.part.walk(30);
    watch.wait(60);
    EXPECT_EQ(watch.store.saved.today()->day, StepDays::day_of(MONDAY));
    EXPECT_EQ(watch.store.saved_today(), 30u);
}

TEST(steps_save_now_writes_late_steps_of_the_day_before_too)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(1000);
    watch.set_clock(MONDAY + AN_HOUR);
    watch.steps.today();
    watch.wait(60);
    EXPECT_EQ(watch.store.saved_on(SUNDAY), 1000u);
    watch.part.walk_asleep(200, 2 * AN_HOUR);
    watch.wake();
    EXPECT_TRUE(watch.steps.save_now());
    EXPECT_EQ(watch.store.saved_on(SUNDAY), 1200u);
}

/* The watch wakes and is switched off, or the counter is, before the loop comes to poll(). */
TEST(steps_of_the_sleep_are_saved_when_the_end_comes_before_the_next_poll)
{
    for (const bool only_the_counter : { false, true }) {
        WalkingWatch watch;
        watch.start();
        watch.part.walk(1000);
        watch.steps.save_now();
        watch.part.walk_asleep(3000, 60);
        watch.steps.watch_was_asleep();
        EXPECT_TRUE(only_the_counter ? watch.steps.switch_off() : watch.steps.save_now());
        EXPECT_EQ(watch.store.saved_today(), 4000u);
        watch.steps.poll();
        EXPECT_EQ(watch.part.times_read, 1);
    }
}

TEST(steps_save_now_does_not_say_saved_as_long_as_steps_have_no_date)
{
    WalkingWatch watch;
    watch.set_clock(std::nullopt);
    watch.start();
    EXPECT_TRUE(watch.steps.save_now());                    /* no step, so nothing is lost */
    watch.part.walk(4000);
    EXPECT_FALSE(watch.steps.save_now());
    EXPECT_EQ(watch.store.times_tried, 0);
    watch.set_clock(SUNDAY);
    EXPECT_TRUE(watch.steps.save_now());                    /* it looks at the clock itself */
    EXPECT_EQ(watch.store.saved_today(), 4000u);
}
#endif
