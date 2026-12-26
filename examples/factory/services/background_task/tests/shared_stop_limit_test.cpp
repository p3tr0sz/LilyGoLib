#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_stop_limit_test.cpp
 * @brief Host tests for the one limit of several tasks.
 */
#include "tools/host_test.h"

#include "deaf_work.h"

#include <thread>

using std::chrono::milliseconds;

constexpr static milliseconds LONG(20000);

TEST(shared_stop_limit_is_for_this_thread_and_as_long_as_it_lives)
{
    EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) == LONG);
    {
        const SharedStopLimit shared(milliseconds(500));
        EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) <= milliseconds(500));
        EXPECT_TRUE(SharedStopLimit::for_this_thread(milliseconds(0)) == milliseconds(0));
        std::thread([] { EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) == LONG); }).join();
        {
            const SharedStopLimit longer(LONG);
            EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) <= milliseconds(500));
            const SharedStopLimit over(milliseconds(0));
            EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) == milliseconds(0));
        }
        std::this_thread::sleep_for(milliseconds(2));
        EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) < milliseconds(500));
    }
    EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) == LONG);
}

/* An app with several of them: each alone could wait for 4 s. */
TEST(background_tasks_that_do_not_end_hold_up_a_closing_only_once)
{
    DeafWork deaf[3];
    BackgroundTask tasks[] = { { "deaf 1", 4096, LONG }, { "deaf 2", 4096, LONG }, { "deaf 3", 4096, LONG } };
    for (int i = 0; i < 3; i++) tasks[i].start(deaf[i].work());
    const auto start = std::chrono::steady_clock::now();
    {
        const SharedStopLimit shared(milliseconds(50));
        for (BackgroundTask &task : tasks) EXPECT_FALSE(task.stop());
    }
    EXPECT_TRUE(std::chrono::steady_clock::now() - start < BackgroundTask::LONGEST_STOP);
    for (DeafWork &work : deaf) work.may_go_on.open();
    for (const char *name : { "deaf 1", "deaf 2", "deaf 3" }) wait_until_gone(name);
}

#endif /* LIFECYCLE_HOST_TEST */
