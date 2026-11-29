#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_scope.cpp
 * @brief Host tests for ResourceScope: held for a C++ scope, given back when it ends.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/resource_counter.h"
#include "../lifecycle/resource_scope.h"

TEST(scope_releases_on_destruction)
{
    fake_resource_t a, b;
    fake_init(&a, "A");
    fake_init(&b, "B");
    const app_resource_t *list[] = { &a.resource, &b.resource, nullptr };
    fake_calls_clear();
    {
        ResourceScope scope(list);
        EXPECT_TRUE(scope.ok());
        EXPECT_STREQ(scope.error(), "");
        EXPECT_STREQ(fake_calls(), "+A +B");
    }
    EXPECT_STREQ(fake_calls(), "+A +B -B -A");
}

TEST(failed_scope_releases_nothing)
{
    fake_resource_t a, b;
    fake_init(&a, "A");
    fake_init(&b, "B");
    b.refuse = true;
    b.refusal = "Not enough memory for Bluetooth (31 KB free).";
    const app_resource_t *list[] = { &a.resource, &b.resource, nullptr };
    fake_calls_clear();
    {
        ResourceScope scope(list);
        EXPECT_FALSE(scope.ok());
        EXPECT_STREQ(scope.error(), "Not enough memory for Bluetooth (31 KB free).");
    }
    EXPECT_STREQ(fake_calls(), "+A !B -A");      /* the rollback only; nothing at scope end */
}

TEST(scope_and_app_share_a_counted_resource)
{
    fake_resource_t stack;
    fake_init(&stack, "Stack");
    resource_counter_t counter = { &stack.resource, {0} };
    const app_resource_t shared = { "Bluetooth", resource_counter_acquire, resource_counter_release, &counter };
    const app_resource_t *list[] = { &shared, nullptr };
    fake_calls_clear();
    app_lease_t app = APP_LEASE_EMPTY;
    app_lease_acquire(&app, list, nullptr);
    {
        ResourceScope web_scan(list);
        EXPECT_TRUE(web_scan.ok());
        EXPECT_EQ(resource_counter_holders(&shared), 2);
    }
    EXPECT_EQ(resource_counter_holders(&shared), 1);
    EXPECT_STREQ(fake_calls(), "+Stack");        /* the app still holds it */
    app_lease_release(&app);
    EXPECT_STREQ(fake_calls(), "+Stack -Stack");
}

#endif /* LIFECYCLE_HOST_TEST */
