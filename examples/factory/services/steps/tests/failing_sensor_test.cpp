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

TEST(steps_queue_that_cannot_be_read_is_given_up_until_the_next_sleep)
{
    LoggedWatch watch;
    watch.start();
    watch.part.failing_reads = 100;
    watch.wake();
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_EQ(watch.part.times_read, BackgroundSteps::READS_AFTER_SLEEP);
    EXPECT_STREQ(test_platform_log(), NOT_READ);

    watch.wake();                                           /* at once, not after the pause of the last failure */
    EXPECT_EQ(watch.part.times_read, BackgroundSteps::READS_AFTER_SLEEP + 1);
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_STREQ(test_platform_log(), NOT_READ);            /* still once */

    watch.part.failing_reads = 0;
    watch.wake();
    watch.part.failing_reads = 100;
    test_platform_clear_log();
    watch.wake();
    for (int second = 0; second < 60; second++) watch.wait(1);
    EXPECT_STREQ(test_platform_log(), NOT_READ);            /* it had worked in between */
}
#endif
