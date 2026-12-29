#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  failing_sensor_test.cpp
 * @brief Host tests for a sensor that refuses to count or whose queue cannot be read: tried again, and told once in the log.
 */
#include "tools/host_test.h"

#include "core/lifecycle/tests/fake_platform.h"
#include "fake_step_parts.h"

namespace {

constexpr char REFUSED[] = "steps: the sensor refuses to count\n";
constexpr char NOT_READ[] = "steps: the sensor's queue cannot be read\n";

struct LoggedWatch : WalkingWatch {
    LoggedWatch() { test_platform_clear_log(); }
};

}   // namespace

TEST(steps_first_report_of_the_sensor_is_in_the_log_once_each_time_it_is_switched_on)
{
    LoggedWatch watch;
    watch.start();
    watch.wait(3);
    EXPECT_STREQ(test_platform_log(), "");                  /* a sensor that is silent is seen by that */
    watch.part.walk(0);
    watch.part.walk(12);
    watch.part.walk(1);
    EXPECT_STREQ(test_platform_log(), "steps: the first report came after 3000 ms, total 0\n");
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(13));

    watch.steps.switch_off();
    watch.steps.switch_on();
    test_platform_clear_log();
    watch.part.walk(2);
    watch.part.walk(2);
    EXPECT_STREQ(test_platform_log(), "steps: the first report came after 0 ms, total 15\n");
}

TEST(steps_ask_a_sensor_that_refused_again_after_a_minute)
{
    LoggedWatch watch;
    watch.part.refuses = true;
    watch.start();
    EXPECT_FALSE(watch.steps.today().has_value());
    watch.wait(59);
    EXPECT_EQ(watch.part.times_asked, 1);
    watch.part.refuses = false;
    watch.wait(1);
    EXPECT_EQ(watch.part.times_asked, 2);
    EXPECT_TRUE(watch.steps.today().has_value());
}

TEST(steps_sensor_that_refuses_is_in_the_log_once_until_it_works_again)
{
    LoggedWatch watch;
    watch.part.refuses = true;
    watch.start();
    for (int minute = 0; minute < 10; minute++) watch.wait(60);
    EXPECT_EQ(watch.part.times_asked, 11);
    EXPECT_STREQ(test_platform_log(), REFUSED);

    watch.part.refuses = false;
    watch.wait(60);
    watch.steps.switch_off();
    test_platform_clear_log();
    watch.part.refuses = true;
    watch.steps.switch_on();
    EXPECT_STREQ(test_platform_log(), REFUSED);
}

TEST(steps_queue_that_was_not_read_is_read_again_after_a_pause)
{
    LoggedWatch watch;
    watch.start();
    watch.part.walk(0);                                     /* the first report, which is in the log */
    test_platform_clear_log();
    watch.part.walk_asleep(300, 60);
    watch.part.failing_reads = 1;
    watch.wake();
    watch.steps.poll();
    watch.wait(1);
    EXPECT_EQ(watch.part.times_read, 1);
    watch.wait(1);
    EXPECT_EQ(watch.part.times_read, 2);
    EXPECT_EQ(watch.steps.today(), std::optional<uint32_t>(300));
    watch.wait(60);
    EXPECT_EQ(watch.part.times_read, 2);
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(steps_queue_that_cannot_be_read_is_tried_five_times_and_then_once_a_minute)
{
    LoggedWatch watch;
    watch.start();
    watch.part.failing_reads = 100;
    watch.wake();
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_EQ(watch.part.times_read, BackgroundSteps::QUICK_READS);
    EXPECT_STREQ(test_platform_log(), NOT_READ);

    watch.wake();                                           /* at once, not after the pause of the last failure */
    EXPECT_EQ(watch.part.times_read, BackgroundSteps::QUICK_READS + 1);
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_EQ(watch.part.times_read, BackgroundSteps::QUICK_READS + 2);
    EXPECT_STREQ(test_platform_log(), NOT_READ);            /* still once */

    watch.part.failing_reads = 0;
    watch.wake();
    watch.part.failing_reads = 100;
    test_platform_clear_log();
    watch.wake();
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_STREQ(test_platform_log(), NOT_READ);            /* it had worked in between */
}

TEST(steps_queue_that_could_not_be_read_for_long_is_counted_when_the_bus_works_again_without_another_sleep)
{
    LoggedWatch watch;
    watch.start();
    watch.part.failing_reads = BackgroundSteps::QUICK_READS;
    watch.part.walk_asleep(3000, 60);
    watch.wake();
    for (int second = 0; second < 90; second++) watch.wait(1);
    EXPECT_EQ(watch.steps.today().value_or(0), 3000u);
}

TEST(steps_end_of_the_watch_reads_a_queue_that_failed_five_times_and_says_when_it_still_cannot)
{
    LoggedWatch watch;
    watch.start();
    watch.part.failing_reads = BackgroundSteps::QUICK_READS + 1;
    watch.part.walk_asleep(3000, 60);
    watch.wake();
    for (int second = 0; second < 20; second++) watch.wait(1);
    EXPECT_FALSE(watch.steps.save_now());
    EXPECT_TRUE(watch.steps.save_now());
    EXPECT_EQ(watch.store.saved_today(), 3000u);
}

TEST(steps_queue_that_cannot_be_read_is_in_the_log_also_when_every_wake_is_short)
{
    LoggedWatch watch;
    watch.start();
    watch.part.failing_reads = 1000;
    for (int wakes = 0; wakes < 50; wakes++) {
        watch.wake();
        for (int second = 0; second < 5; second++) watch.wait(1);
    }
    EXPECT_STREQ(test_platform_log(), NOT_READ);
}
#endif
