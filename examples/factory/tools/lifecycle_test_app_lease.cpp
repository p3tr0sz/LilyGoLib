#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_app_lease.cpp
 * @brief Host tests for app_lease: taken all or nothing, given back once, shared resources counted.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/app_lease.h"
#include "../lifecycle/resource_counter.h"

TEST(lease_takes_and_gives_back)
{
    fake_resource_t a, b;
    fake_init(&a, "A");
    fake_init(&b, "B");
    const app_resource_t *list[] = { &a.resource, &b.resource, nullptr };
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    resource_error_t error = {};
    EXPECT_TRUE(app_lease_acquire(&lease, list, &error));
    EXPECT_TRUE(app_lease_holds(&lease));
    app_lease_release(&lease);
    EXPECT_FALSE(app_lease_holds(&lease));
    EXPECT_STREQ(fake_calls(), "+A +B -B -A");
}

TEST(null_list_is_light_app)
{
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    resource_error_t error = {};
    EXPECT_TRUE(app_lease_acquire(&lease, nullptr, &error));
    EXPECT_FALSE(app_lease_holds(&lease));
    app_lease_release(&lease);
    EXPECT_STREQ(fake_calls(), "");
}

TEST(double_release_is_noop)
{
    fake_resource_t a;
    fake_init(&a, "A");
    const app_resource_t *list[] = { &a.resource, nullptr };
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    app_lease_acquire(&lease, list, nullptr);
    app_lease_release(&lease);
    app_lease_release(&lease);
    EXPECT_STREQ(fake_calls(), "+A -A");
}

TEST(lease_release_without_acquire_is_noop)
{
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    app_lease_release(&lease);
    EXPECT_STREQ(fake_calls(), "");
}

TEST(refused_lease_holds_nothing)
{
    fake_resource_t a, b;
    fake_init(&a, "A");
    fake_init(&b, "B");
    b.refuse = true;
    b.refusal = "Not enough memory for Bluetooth (31 KB free).";
    const app_resource_t *list[] = { &a.resource, &b.resource, nullptr };
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    resource_error_t error = {};
    EXPECT_FALSE(app_lease_acquire(&lease, list, &error));
    EXPECT_FALSE(app_lease_holds(&lease));
    EXPECT_STREQ(error.message, "Not enough memory for Bluetooth (31 KB free).");
    app_lease_release(&lease);
    EXPECT_STREQ(fake_calls(), "+A !B -A");
}

TEST(acquire_while_holding_gives_the_old_list_back_first)
{
    fake_resource_t a, b;
    fake_init(&a, "A");
    fake_init(&b, "B");
    const app_resource_t *first[] = { &a.resource, nullptr };
    const app_resource_t *second[] = { &b.resource, nullptr };
    fake_calls_clear();
    app_lease_t lease = APP_LEASE_EMPTY;
    app_lease_acquire(&lease, first, nullptr);
    app_lease_acquire(&lease, second, nullptr);
    app_lease_release(&lease);
    EXPECT_STREQ(fake_calls(), "+A -A +B -B");
}

TEST(two_leases_share_one_acquire)
{
    fake_resource_t stack;
    fake_init(&stack, "Stack");
    resource_counter_t counter = { &stack.resource, {0} };
    const app_resource_t shared = { "Bluetooth", resource_counter_acquire, resource_counter_release, &counter };
    const app_resource_t *list[] = { &shared, nullptr };
    fake_calls_clear();
    app_lease_t app = APP_LEASE_EMPTY, web_tool = APP_LEASE_EMPTY;
    EXPECT_TRUE(app_lease_acquire(&app, list, nullptr));
    EXPECT_TRUE(app_lease_acquire(&web_tool, list, nullptr));
    EXPECT_EQ(resource_counter_holders(&shared), 2);
    app_lease_release(&app);
    EXPECT_STREQ(fake_calls(), "+Stack");
    app_lease_release(&web_tool);
    EXPECT_STREQ(fake_calls(), "+Stack -Stack");
}

#endif /* LIFECYCLE_HOST_TEST */
