#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_steps_test.cpp
 * @brief Host tests for the counter as a whole: the switch, the sensor, sleep, midnight and restarts.
 */
#include "tools/host_test.h"

#include "fake_step_parts.h"

TEST(steps_are_counted_without_anybody_looking)
{
    WalkingWatch watch;
    watch.start();
    EXPECT_TRUE(watch.steps.is_on());
    watch.part.walk(7);
    watch.wait(60);
    watch.part.walk(5);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(12));
}

TEST(steps_of_a_switched_off_counter_are_not_counted_and_the_number_is_kept)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(100);
    EXPECT_TRUE(watch.steps.switch_off());
    EXPECT_FALSE(watch.part.is_on());
    EXPECT_FALSE(watch.steps.today().has_value());
    EXPECT_EQ(watch.store.saved_switch, std::optional<bool>(false));
    EXPECT_EQ(watch.store.saved_today(), 100u);        /* at once, not after half a minute */
    watch.wait(3600);
    EXPECT_FALSE(watch.part.is_on());
    watch.part.total += 5000;                               /* should the sensor count on by itself */

    EXPECT_TRUE(watch.steps.switch_on());
    EXPECT_EQ(watch.store.saved_switch, std::optional<bool>(true));
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(100));
    watch.part.walk(1);                                     /* tells where it stands */
    watch.part.walk(9);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(109));
}

TEST(steps_switched_off_over_midnight_start_at_zero)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(100);
    watch.steps.switch_off();
    watch.wait(A_DAY);
    watch.steps.switch_on();
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(0));
}

TEST(steps_switch_that_is_off_at_the_start_leaves_the_sensor_off)
{
    WalkingWatch watch;
    watch.store.saved = kept({ { StepDays::day_of(SUNDAY), 40 } });
    watch.start(false);
    watch.wait(60);
    EXPECT_FALSE(watch.steps.is_on());
    EXPECT_EQ(watch.part.times_asked, 0);
    EXPECT_FALSE(watch.steps.today().has_value());
    watch.steps.switch_on();
    watch.part.walk(2);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(42));
}

TEST(steps_switch_is_written_once_and_again_after_a_failure)
{
    WalkingWatch watch;
    watch.start();
    EXPECT_TRUE(watch.steps.switch_on());                   /* as the file has it */
    EXPECT_EQ(watch.store.times_switch_tried, 0);
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.steps.switch_off());
    EXPECT_FALSE(watch.steps.is_on());                      /* it holds all the same */
    EXPECT_FALSE(watch.steps.switch_off());
    watch.store.is_writable = true;
    EXPECT_TRUE(watch.steps.switch_off());
    EXPECT_TRUE(watch.steps.switch_off());
    EXPECT_EQ(watch.store.times_switch_tried, 3);
}

TEST(steps_of_a_board_that_cannot_count_are_never_there)
{
    WalkingWatch parts;
    BackgroundSteps steps({ false, parts.part, parts.store, FakeTimes::milliseconds, FakeTimes::time_of_day });
    steps.start(true);
    steps.poll();
    EXPECT_FALSE(steps.is_on());
    EXPECT_FALSE(steps.switch_on());
    EXPECT_FALSE(steps.today().has_value());
    EXPECT_FALSE(steps.last_days().has_value());
    EXPECT_EQ(parts.part.times_asked, 0);
    steps.watch_was_asleep();                               /* its chip is read all the same, for the motion sensor */
    steps.poll();
    EXPECT_EQ(parts.part.times_read, 1);
}

TEST(steps_wait_for_a_sensor_that_is_still_being_prepared)
{
    WalkingWatch watch;
    watch.part.ready = false;
    watch.start();
    EXPECT_FALSE(watch.steps.today().has_value());
    watch.wake();
    EXPECT_EQ(watch.part.times_read, 0);
    watch.part.ready = true;
    watch.steps.poll();
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(0));
}

TEST(steps_walked_asleep_before_midnight_are_not_of_the_new_day)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(1000);
    watch.set_clock(MONDAY + 7 * AN_HOUR);
    watch.part.walk_asleep(300, 9 * AN_HOUR);
    watch.part.walk_asleep(20, 6 * AN_HOUR);
    watch.part.walk_asleep(5, 0);
    watch.wake();
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(25));
    watch.steps.save_now();
    EXPECT_EQ(watch.store.saved_on(SUNDAY), 1300u);
    watch.part.walk(1);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(26));
}

TEST(steps_queue_is_read_once_after_each_sleep_with_one_look_at_the_clock)
{
    WalkingWatch watch;
    watch.start();
    for (int i = 0; i < 500; i++) watch.part.walk_asleep(2, 500 - i);
    FakeTimes::times_read = 0;
    watch.steps.watch_was_asleep();
    EXPECT_EQ(watch.part.times_read, 0);                    /* the display first */
    watch.steps.poll();
    watch.steps.poll();
    EXPECT_EQ(watch.part.times_read, 1);
    EXPECT_EQ(FakeTimes::times_read, 1);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(1000));
}

TEST(steps_queue_is_read_with_the_counter_off_too)
{
    WalkingWatch watch;
    watch.start(false);
    watch.wake();
    EXPECT_EQ(watch.part.times_read, 1);
}

TEST(steps_follow_the_clock_at_midnight_while_awake)
{
    WalkingWatch watch;
    watch.start();
    watch.set_clock(MONDAY - 1);
    watch.part.walk(10);
    watch.set_clock(MONDAY);
    watch.part.walk(3);                                     /* before anybody asks for today */
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(3));
}

/* As the one before, but on a watch that slept. */
TEST(steps_follow_the_clock_at_midnight_after_a_sleep_too)
{
    WalkingWatch watch;
    watch.start();
    watch.wake();
    watch.set_clock(MONDAY - 1);
    watch.part.walk(10);
    watch.set_clock(MONDAY);
    watch.part.walk(3);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(3));
}

TEST(steps_of_the_last_days_end_with_today_and_follow_the_clock)
{
    WalkingWatch watch;
    watch.store.saved = kept({ { StepDays::day_of(SUNDAY), 40 }, { StepDays::day_of(SUNDAY) - 6, 9000 } });
    watch.start();
    watch.part.walk(2);
    const LastDays sunday = watch.steps.last_days().value();
    EXPECT_EQ(sunday.today, StepDays::day_of(SUNDAY));
    EXPECT_EQ(sunday.steps[6], std::optional<uint32_t>(42));
    EXPECT_EQ(sunday.steps[0], std::optional<uint32_t>(9000));
    for (int i = 1; i < 6; i++) EXPECT_FALSE(sunday.steps[i].has_value());
    watch.set_clock(MONDAY);
    const LastDays monday = watch.steps.last_days().value();    /* before anybody asks for today */
    EXPECT_EQ(monday.today, StepDays::day_of(MONDAY));
    EXPECT_EQ(monday.steps[6], std::optional<uint32_t>(0));
    EXPECT_EQ(monday.steps[5], std::optional<uint32_t>(42));
    EXPECT_FALSE(monday.steps[0].has_value());
}

TEST(steps_of_the_last_days_are_there_with_the_counter_off_which_counts_no_day)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(100);
    watch.steps.switch_off();
    EXPECT_EQ(watch.steps.last_days()->steps[6], std::optional<uint32_t>(100));
    watch.set_clock(MONDAY);
    EXPECT_EQ(watch.steps.last_days()->steps[5], std::optional<uint32_t>(100));
    EXPECT_FALSE(watch.steps.last_days()->steps[6].has_value());
}

TEST(steps_of_the_last_days_wait_for_a_date)
{
    WalkingWatch watch;
    watch.set_clock(std::nullopt);
    watch.start();
    watch.part.walk(8);
    EXPECT_FALSE(watch.steps.last_days().has_value());
    watch.set_clock(SUNDAY);
    EXPECT_EQ(watch.steps.last_days()->steps[6], std::optional<uint32_t>(8));
}

/* The RTC does not answer for a while: steps wait for the next date and are not put on the last one. */
TEST(steps_walked_while_the_clock_does_not_answer_belong_to_the_next_date)
{
    WalkingWatch watch;
    watch.start();
    watch.part.walk(100);
    watch.set_clock(std::nullopt);
    watch.part.walk(7);
    watch.set_clock(MONDAY + 60);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(7));
}

TEST(steps_with_a_clock_that_does_not_know_the_time_are_shown_and_counted_later)
{
    WalkingWatch watch;
    watch.set_clock(std::nullopt);
    watch.start();
    watch.part.walk(8);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(8));
    watch.wait(60);
    EXPECT_EQ(watch.store.times_tried, 0);                  /* without a date there is nothing to save */
    watch.set_clock(SUNDAY);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(8));
}
#endif
