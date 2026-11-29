#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_open_app_lease.cpp
 * @brief Host tests for open_app_lease: the launcher's one lease, taken at launch and given back
 *        in menu_show(), and the name of the app it is for, which its parts see.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/open_app_lease.h"

#include <string>

TEST(open_app_takes_then_returns)
{
    fake_resource_t a;
    fake_init(&a, "A");
    const app_resource_t *list[] = { &a.resource, nullptr };
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take("BLE Scanner", list, &error));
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
    EXPECT_STREQ(open_app_lease_app(), "");
}

TEST(light_app_holds_nothing)
{
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take("Timer", nullptr, &error));
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    EXPECT_STREQ(open_app_lease_app(), "Timer");
    open_app_lease_return();
    EXPECT_STREQ(fake_calls(), "");
}

TEST(refused_open_holds_nothing_and_names_no_app)
{
    fake_resource_t a;
    fake_init(&a, "A");
    a.refuse = true;
    a.refusal = "Stop Wi-Fi Sniffer first.";
    const app_resource_t *list[] = { &a.resource, nullptr };
    fake_calls_clear();
    resource_error_t error = {};
    EXPECT_FALSE(open_app_lease_take("BLE Scanner", list, &error));
    EXPECT_STREQ(error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    EXPECT_STREQ(open_app_lease_app(), "");
    open_app_lease_return();
    EXPECT_STREQ(fake_calls(), "!A");
}

/* A part that writes down the app it works for when it starts and when it stops. */
static std::string s_seen;
static bool seeing_acquire(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    (void)error;
    s_seen += std::string("+") + open_app_lease_app();
    return true;
}
static void seeing_release(const app_resource_t *self)
{
    (void)self;
    s_seen += std::string(" -") + open_app_lease_app();
}

TEST(its_parts_see_the_app_while_they_start_and_stop_and_after_the_return_none)
{
    const app_resource_t seeing = { "Seeing", seeing_acquire, seeing_release, nullptr };
    const app_resource_t *list[] = { &seeing, nullptr };
    s_seen.clear();
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take("BLE Scanner", list, &error));
    EXPECT_STREQ(open_app_lease_app(), "BLE Scanner");
    open_app_lease_return();
    EXPECT_STREQ(s_seen.c_str(), "+BLE Scanner -BLE Scanner");
    EXPECT_STREQ(open_app_lease_app(), "");
}

TEST(a_null_or_long_app_name_is_safe)
{
    resource_error_t error = {};
    EXPECT_TRUE(open_app_lease_take(nullptr, nullptr, &error));
    EXPECT_STREQ(open_app_lease_app(), "");
    open_app_lease_return();
    EXPECT_TRUE(open_app_lease_take("An app name far longer than the thirty-one characters kept",
                                    nullptr, &error));
    EXPECT_EQ(std::string(open_app_lease_app()).size(), (size_t)31);
    open_app_lease_return();
}

#endif /* LIFECYCLE_HOST_TEST */
