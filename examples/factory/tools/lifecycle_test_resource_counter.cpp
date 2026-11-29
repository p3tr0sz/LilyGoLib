#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_counter.cpp
 * @brief Host tests for resource_counter: one bring-up for many holders, down after the last.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/resource_counter.h"

struct counted_fake {
    fake_resource_t inner;
    resource_counter_t counter;
    app_resource_t shared;

    counted_fake()
    {
        fake_init(&inner, "A");
        counter.inner = &inner.resource;   /* resource_counter_t is not assignable (atomic holders) */
        counter.holders = 0;
        shared = { "Shared A", resource_counter_acquire, resource_counter_release, &counter };
        fake_calls_clear();
    }
};

TEST(first_acquire_calls_resource)
{
    counted_fake f;
    resource_error_t error = {};
    EXPECT_TRUE(f.shared.acquire(&f.shared, &error));
    EXPECT_STREQ(fake_calls(), "+A");
    EXPECT_EQ(resource_counter_holders(&f.shared), 1);
}

TEST(second_acquire_only_counts)
{
    counted_fake f;
    resource_error_t error = {};
    EXPECT_TRUE(f.shared.acquire(&f.shared, &error));
    EXPECT_TRUE(f.shared.acquire(&f.shared, &error));
    EXPECT_STREQ(fake_calls(), "+A");
    EXPECT_EQ(resource_counter_holders(&f.shared), 2);
}

TEST(last_release_calls_release)
{
    counted_fake f;
    resource_error_t error = {};
    f.shared.acquire(&f.shared, &error);
    f.shared.acquire(&f.shared, &error);
    f.shared.release(&f.shared);
    EXPECT_STREQ(fake_calls(), "+A");
    f.shared.release(&f.shared);
    EXPECT_STREQ(fake_calls(), "+A -A");
    EXPECT_EQ(resource_counter_holders(&f.shared), 0);
    EXPECT_EQ(f.inner.acquired, 0);
}

TEST(failed_acquire_leaves_count_zero_and_passes_the_reason)
{
    counted_fake f;
    f.inner.refuse = true;
    f.inner.refusal = "Not enough memory for A (31 KB free).";
    resource_error_t error = {};
    EXPECT_FALSE(f.shared.acquire(&f.shared, &error));
    EXPECT_EQ(resource_counter_holders(&f.shared), 0);
    EXPECT_STREQ(error.message, "Not enough memory for A (31 KB free).");
    f.shared.release(&f.shared);                 /* nothing held: the inner is not released */
    EXPECT_STREQ(fake_calls(), "!A");
}

TEST(acquire_after_a_refusal_brings_it_up)
{
    counted_fake f;
    resource_error_t error = {};
    f.inner.refuse = true;
    EXPECT_FALSE(f.shared.acquire(&f.shared, &error));
    f.inner.refuse = false;
    EXPECT_TRUE(f.shared.acquire(&f.shared, &error));
    EXPECT_STREQ(fake_calls(), "!A +A");
    EXPECT_EQ(resource_counter_holders(&f.shared), 1);
}

TEST(release_without_acquire_is_noop)
{
    counted_fake f;
    f.shared.release(&f.shared);
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_EQ(resource_counter_holders(&f.shared), 0);
}

TEST(holders_never_wrap)
{
    counted_fake f;
    resource_error_t error = {};
    for (int i = 0; i < 255; i++) f.shared.acquire(&f.shared, &error);
    EXPECT_EQ(resource_counter_holders(&f.shared), 255);
    EXPECT_FALSE(f.shared.acquire(&f.shared, &error));
    EXPECT_STREQ(error.message, "Shared A is busy.");
    EXPECT_EQ(resource_counter_holders(&f.shared), 255);
    EXPECT_STREQ(fake_calls(), "+A");
}

TEST(error_helpers_tolerate_null)
{
    resource_error_set(nullptr, "ignored %d", 1);
    resource_error_clear(nullptr);
    resource_error_t error;
    resource_error_set(&error, "%s failed to start.", "Bluetooth");
    EXPECT_STREQ(error.message, "Bluetooth failed to start.");
    resource_error_clear(&error);
    EXPECT_STREQ(error.message, "");
}

#endif /* LIFECYCLE_HOST_TEST */
