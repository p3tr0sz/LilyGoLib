#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  wait_within_test.cpp
 * @brief Host tests for wait_within, with a condition variable that wakes up when it likes.
 */
#include "tools/host_test.h"

#include "core/lifecycle/wait_within.h"

#include <condition_variable>
#include <thread>

namespace {

using std::chrono::milliseconds;
using Clock = std::chrono::steady_clock;

constexpr milliseconds LONG(20000);                 /* never reached */

/* As on the watch while its clock is set forward: every wait is over at once. It has no wait_for() with a condition,
 * which is the one that must not be used. */
struct HastyCondition {
    template <typename Time>
    void wait_for(std::unique_lock<std::mutex> &lock, Time)
    {
        lock.unlock();
        std::this_thread::sleep_for(milliseconds(1));
        lock.lock();
    }
};

}  // namespace

TEST(wait_lasts_its_limit_although_the_condition_wakes_up_too_early)
{
    std::mutex mutex;
    HastyCondition changed;
    std::unique_lock<std::mutex> lock(mutex);
    const auto start = Clock::now();
    EXPECT_FALSE(wait_within(milliseconds(50), changed, lock, [] { return false; }));
    EXPECT_TRUE(Clock::now() - start >= milliseconds(50));
}

TEST(wait_ends_when_another_thread_is_done)
{
    std::mutex mutex;
    std::condition_variable changed;
    bool is_done = false;
    std::unique_lock<std::mutex> lock(mutex);
    std::thread other([&] {
        std::lock_guard<std::mutex> other_lock(mutex);
        is_done = true;
        changed.notify_all();
    });
    EXPECT_TRUE(wait_within(LONG, changed, lock, [&] { return is_done; }));
    lock.unlock();
    other.join();
}

TEST(what_is_done_already_needs_no_wait)
{
    std::mutex mutex;
    std::condition_variable changed;
    std::unique_lock<std::mutex> lock(mutex);
    EXPECT_TRUE(wait_within(milliseconds(0), changed, lock, [] { return true; }));
}

#endif /* LIFECYCLE_HOST_TEST */
