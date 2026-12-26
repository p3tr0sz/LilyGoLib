#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  prepared_lock_test.cpp
 * @brief Host tests for the mutex and the condition that ask for their memory when they are made.
 */
#include "tools/host_test.h"

#include "core/time/steady_wait.h"
#include "services/background_task/prepared_lock.h"

#include <thread>

/* macOS too makes a mutex and a condition ready when they are used first, and marks those. */
#ifdef __APPLE__
TEST(prepared_mutex_and_condition_are_ready_when_they_are_made)
{
    std::mutex plain_mutex;
    PreparedMutex mutex;
    EXPECT_TRUE(mutex.native_handle()->__sig != plain_mutex.native_handle()->__sig);
    plain_mutex.lock();
    plain_mutex.unlock();
    EXPECT_TRUE(mutex.native_handle()->__sig == plain_mutex.native_handle()->__sig);

    std::condition_variable plain_condition;
    PreparedCondition condition;
    EXPECT_TRUE(condition.native_handle()->__sig != plain_condition.native_handle()->__sig);
}
#endif

TEST(prepared_mutex_and_condition_work_as_those_of_the_library)
{
    PreparedMutex mutex;
    PreparedCondition changed;
    bool is_done = false;
    std::unique_lock<std::mutex> lock(mutex);
    std::thread other([&] {
        EXPECT_FALSE(mutex.try_lock());
        std::lock_guard<std::mutex> other_lock(mutex);
        is_done = true;
        changed.notify_all();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    EXPECT_TRUE(steady_wait(changed, lock, std::chrono::seconds(20), [&] { return is_done; }));
    lock.unlock();
    other.join();
}
#endif /* LIFECYCLE_HOST_TEST */
