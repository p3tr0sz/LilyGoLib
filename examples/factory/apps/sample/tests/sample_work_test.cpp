#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  sample_work_test.cpp
 * @brief Host tests for the work of the sample app; those of the task itself are in services/background_task/tests/.
 */
#include "apps/sample/application/sample_work.h"

#include "tools/host_test.h"

#include <string>
#include <thread>

static std::string state_when_not_busy(const sample::SampleWork &work)
{
    while (std::string(work.state()) == "busy") std::this_thread::yield();
    return work.state();
}

TEST(sample_work_goes_on_until_the_app_is_closed)
{
    sample::SampleWork work;
    EXPECT_STREQ(work.state(), "idle");
    work.start();
    EXPECT_STREQ(work.state(), "busy");
    work.start_failing();                   /* one at a time */
    EXPECT_STREQ(work.state(), "busy");
}

TEST(sample_work_that_fails_says_so_and_starts_again)
{
    sample::SampleWork work;
    work.start_failing();
    EXPECT_EQ(state_when_not_busy(work), "failed");
    work.start();
    EXPECT_STREQ(work.state(), "busy");
}
#endif
