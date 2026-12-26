#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  sample_work_test.cpp
 * @brief Host tests for the work of the sample app; those of the task itself are in services/background_task/tests/.
 */
#include "apps/sample/application/sample_work.h"

#include "core/lifecycle/refusal_switch.h"
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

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

TEST(sample_work_without_memory_for_its_task_says_so_and_starts_when_there_is_some)
{
    sample::SampleWork work;
    refusal_switch_arm("sample");
    work.start();
    EXPECT_STREQ(work.state(), "no memory");
    work.start();
    EXPECT_STREQ(work.state(), "busy");
}

TEST(sample_work_does_not_start_beside_that_of_the_app_before)
{
    struct Deaf final : TaskWork {
        bool run(StopSign &) override { return may_go_on.wait(), true; }
        Gate may_go_on;
    };
    const auto deaf = std::make_shared<Deaf>();
    BackgroundTask("sample", 4096, std::chrono::milliseconds(0)).start(deaf);       /* closed at once */
    sample::SampleWork work;
    work.start();
    EXPECT_STREQ(work.state(), "the last one still runs");
    deaf->may_go_on.open();
    while (std::string(work.state()) != "busy") work.start();
}
#endif
