#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_open_app_lease.cpp
 * @brief Host tests for open_app_lease: the launcher's one lease, taken at launch and given back
 *        in menu_show().
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/open_app_lease.h"

TEST(open_app_takes_then_returns)
{
    fake_resource_t a;
    fake_init(&a, "A");
    const app_resource_t *list[] = { &a.resource, nullptr };
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take(list, &error));
    EXPECT_TRUE(open_app_lease_held() == list);
    open_app_lease_return();
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    EXPECT_STREQ(fake_calls(), "+A -A");
}

TEST(menu_show_without_an_open_app_returns_nothing)
{
    fake_calls_clear();
    open_app_lease_return();
    open_app_lease_return();
    EXPECT_STREQ(fake_calls(), "");
}

TEST(light_app_holds_nothing)
{
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take(nullptr, &error));
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    open_app_lease_return();
    EXPECT_STREQ(fake_calls(), "");
}

TEST(refused_open_holds_nothing)
{
    fake_resource_t a;
    fake_init(&a, "A");
    a.refuse = true;
    a.refusal = "Stop Wi-Fi Sniffer first.";
    const app_resource_t *list[] = { &a.resource, nullptr };
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_FALSE(open_app_lease_take(list, &error));
    EXPECT_STREQ(error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    open_app_lease_return();
    EXPECT_STREQ(fake_calls(), "!A");
}

#endif /* LIFECYCLE_HOST_TEST */
