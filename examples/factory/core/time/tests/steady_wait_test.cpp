#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  steady_wait_test.cpp
 * @brief Host tests for steady_wait, with condition variables that behave as the watch's does while its clock is set.
 *        They have no wait_for() with a condition, which is the one that must not be used.
 */
#include "tools/host_test.h"

#include "core/time/steady_wait.h"

#include <condition_variable>
#include <thread>

namespace {

using std::chrono::milliseconds;
using std::chrono::steady_clock;

constexpr milliseconds LONG(20000);                 /* never reached */

bool never() { return false; }

/* The clock is set forward, or somebody wakes the thread without a cause: every wait is over at once. */
struct HastyCondition {
    void wait_for(std::unique_lock<std::mutex> &lock, milliseconds)
    {
        waits++;
        lock.unlock();
        std::this_thread::sleep_for(milliseconds(1));
        lock.lock();
    }
    int waits = 0;
};

/* The clock is set back during the wait: it lasts as long as asked, but says that there is time left. */
struct TimelessCondition {
    std::cv_status wait_for(std::unique_lock<std::mutex> &lock, milliseconds time)
    {
        lock.unlock();
        std::this_thread::sleep_for(time);
        lock.lock();
        at_the_end();
        return std::cv_status::no_timeout;
    }
    void (*at_the_end)() = [] {};
};

struct AskedFor {
    void wait_for(std::unique_lock<std::mutex> &, milliseconds time) { longest = std::max(longest, time); }
    milliseconds longest{0};
};

bool s_is_done = false;

}  // namespace

TEST(steady_wait_lasts_its_limit_when_the_clock_is_set_forward_or_it_is_woken_without_cause)
{
    std::mutex mutex;
    HastyCondition changed;
    std::unique_lock<std::mutex> lock(mutex);
    const auto start = steady_clock::now();
    EXPECT_FALSE(steady_wait(changed, lock, milliseconds(50), never));
    EXPECT_TRUE(steady_clock::now() - start >= milliseconds(50));
    EXPECT_TRUE(changed.waits > 1);
    EXPECT_TRUE(lock.owns_lock());
}

TEST(steady_wait_ends_at_its_limit_when_the_clock_is_set_back)
{
    std::mutex mutex;
    TimelessCondition changed;
    std::unique_lock<std::mutex> lock(mutex);
    const auto start = steady_clock::now();
    EXPECT_FALSE(steady_wait(changed, lock, milliseconds(50), never));
    EXPECT_TRUE(steady_clock::now() - start < LONG / 2);
}

TEST(steady_wait_counts_what_is_done_at_the_last_moment)
{
    std::mutex mutex;
    TimelessCondition changed;
    s_is_done = false;
    changed.at_the_end = [] { s_is_done = true; };
    std::unique_lock<std::mutex> lock(mutex);
    EXPECT_TRUE(steady_wait(changed, lock, milliseconds(20), [] { return s_is_done; }));
}

TEST(steady_wait_ends_when_another_thread_is_done)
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
    EXPECT_TRUE(steady_wait(changed, lock, LONG, [&] { return is_done; }));
    lock.unlock();
    other.join();
}

TEST(steady_wait_of_zero_or_less_asks_once_and_does_not_wait)
{
    std::mutex mutex;
    HastyCondition changed;
    std::unique_lock<std::mutex> lock(mutex);
    for (const milliseconds limit : { milliseconds(0), milliseconds(-5), milliseconds::min() }) {
        int asked = 0;
        EXPECT_FALSE(steady_wait(changed, lock, limit, [&] { asked++; return false; }));
        EXPECT_EQ(asked, 1);
        EXPECT_TRUE(steady_wait(changed, lock, limit, [] { return true; }));
    }
    EXPECT_EQ(changed.waits, 0);
}

TEST(steady_wait_with_the_longest_limit_does_not_overflow)
{
    std::mutex mutex;
    AskedFor changed;
    std::unique_lock<std::mutex> lock(mutex);
    int asked = 0;
    EXPECT_TRUE(steady_wait(changed, lock, milliseconds::max(), [&] { return ++asked == 3; }));
    EXPECT_TRUE(changed.longest > milliseconds(0));
    EXPECT_TRUE(changed.longest <= std::chrono::hours(1));
}

#endif /* LIFECYCLE_HOST_TEST */
