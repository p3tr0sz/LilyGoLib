#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_locked_resource.cpp
 * @brief Host tests for locked_resource: the inner resource runs inside the lock, and the lock is
 *        always given back — also when the inner refuses. One test races real threads on a shared
 *        counter behind a std::mutex.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/locked_resource.h"
#include "../lifecycle/resource_counter.h"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static std::string s_lock_log;
static void fake_lock(void) { s_lock_log += "L"; }
static void fake_unlock(void) { s_lock_log += "U"; }

TEST(acquire_and_release_run_inside_the_lock)
{
    fake_resource_t inner;
    fake_init(&inner, "A");
    locked_resource_t locked = { &inner.resource, fake_lock, fake_unlock };
    const app_resource_t resource = { "A", locked_resource_acquire, locked_resource_release, &locked };
    fake_calls_clear();
    s_lock_log.clear();
    resource_error_t error = {};
    EXPECT_TRUE(resource.acquire(&resource, &error));
    EXPECT_STREQ(s_lock_log.c_str(), "LU");
    resource.release(&resource);
    EXPECT_STREQ(s_lock_log.c_str(), "LULU");
    EXPECT_STREQ(fake_calls(), "+A -A");
}

TEST(a_refusal_still_unlocks_and_passes_the_reason)
{
    fake_resource_t inner;
    fake_init(&inner, "A");
    inner.refuse = true;
    inner.refusal = "Not enough memory for Bluetooth (31 KB free).";
    locked_resource_t locked = { &inner.resource, fake_lock, fake_unlock };
    const app_resource_t resource = { "A", locked_resource_acquire, locked_resource_release, &locked };
    s_lock_log.clear();
    resource_error_t error = {};
    EXPECT_FALSE(resource.acquire(&resource, &error));
    EXPECT_STREQ(s_lock_log.c_str(), "LU");
    EXPECT_STREQ(error.message, "Not enough memory for Bluetooth (31 KB free).");
}

/* The real use: many threads take and give back one shared counter. Brought up once per holder
 * streak; every acquire is matched; the counter ends at zero with the inner released. */
static std::mutex s_counter_mutex;
static void counter_lock(void) { s_counter_mutex.lock(); }
static void counter_unlock(void) { s_counter_mutex.unlock(); }
static std::atomic<int> s_up{0}, s_ups{0}, s_bad{0};

static bool up_acquire(const app_resource_t *, resource_error_t *)
{
    if (s_up.fetch_add(1) != 0) s_bad++;       /* brought up while already up: the lock failed */
    s_ups++;
    return true;
}

static void up_release(const app_resource_t *)
{
    if (s_up.fetch_sub(1) != 1) s_bad++;
}

TEST(threads_share_a_locked_counter_safely)
{
    const app_resource_t stack = { "Stack", up_acquire, up_release, nullptr };
    resource_counter_t counter = { &stack, {0} };
    const app_resource_t counted = { "Bluetooth", resource_counter_acquire, resource_counter_release, &counter };
    locked_resource_t locked = { &counted, counter_lock, counter_unlock };
    const app_resource_t shared = { "Bluetooth", locked_resource_acquire, locked_resource_release, &locked };

    std::vector<std::thread> threads;
    for (int t = 0; t < 8; t++) {
        threads.emplace_back([&shared] {
            for (int i = 0; i < 2000; i++) {
                resource_error_t error = {};
                if (shared.acquire(&shared, &error)) shared.release(&shared);
            }
        });
    }
    for (auto &t : threads) t.join();
    EXPECT_EQ(s_bad.load(), 0);
    EXPECT_EQ(s_up.load(), 0);
    EXPECT_EQ(resource_counter_holders(&counted), 0);
    EXPECT_TRUE(s_ups.load() >= 1);
}

#endif /* LIFECYCLE_HOST_TEST */
