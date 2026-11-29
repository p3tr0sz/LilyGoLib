#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_chain.cpp
 * @brief Host tests for resource_chain: all or nothing, in order, rolled back in reverse.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/resource_chain.h"

struct three_fakes {
    fake_resource_t a, b, c;
    const app_resource_t *list[4];

    three_fakes()
    {
        fake_init(&a, "A");
        fake_init(&b, "B");
        fake_init(&c, "C");
        list[0] = &a.resource;
        list[1] = &b.resource;
        list[2] = &c.resource;
        list[3] = nullptr;
        fake_calls_clear();
    }
};

TEST(acquires_in_order)
{
    three_fakes f;
    resource_error_t error = {};
    EXPECT_TRUE(resource_chain_acquire_list(f.list, &error));
    EXPECT_STREQ(fake_calls(), "+A +B +C");
}

TEST(releases_in_reverse_order)
{
    three_fakes f;
    resource_error_t error = {};
    resource_chain_acquire_list(f.list, &error);
    fake_calls_clear();
    resource_chain_release_list(f.list);
    EXPECT_STREQ(fake_calls(), "-C -B -A");
}

TEST(rolls_back_in_reverse_on_failure)
{
    three_fakes f;
    f.c.refuse = true;
    f.c.refusal = "Stop Wi-Fi Sniffer first.";
    resource_error_t error = {};
    EXPECT_FALSE(resource_chain_acquire_list(f.list, &error));
    EXPECT_STREQ(fake_calls(), "+A +B !C -B -A");
    EXPECT_STREQ(error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_EQ(f.a.acquired + f.b.acquired + f.c.acquired, 0);
}

TEST(failure_at_the_first_part_releases_nothing)
{
    three_fakes f;
    f.a.refuse = true;
    resource_error_t error = {};
    EXPECT_FALSE(resource_chain_acquire_list(f.list, &error));
    EXPECT_STREQ(fake_calls(), "!A");
}

TEST(error_message_names_failing_resource)
{
    three_fakes f;
    f.b.refuse = true;                   /* refuses without saying why */
    resource_error_t error = {};
    EXPECT_FALSE(resource_chain_acquire_list(f.list, &error));
    EXPECT_STREQ(error.message, "B couldn't start.");
}

TEST(null_and_empty_lists_succeed)
{
    fake_calls_clear();
    const app_resource_t *empty[] = { nullptr };
    resource_error_t error = {};
    EXPECT_TRUE(resource_chain_acquire_list(nullptr, &error));
    EXPECT_TRUE(resource_chain_acquire_list(empty, &error));
    resource_chain_release_list(nullptr);
    resource_chain_release_list(empty);
    EXPECT_STREQ(fake_calls(), "");
}

TEST(success_leaves_no_message)
{
    three_fakes f;
    resource_error_t error;
    resource_error_set(&error, "left over");
    EXPECT_TRUE(resource_chain_acquire_list(f.list, &error));
    EXPECT_STREQ(error.message, "");
}

TEST(null_error_is_allowed)
{
    three_fakes f;
    f.b.refuse = true;
    EXPECT_FALSE(resource_chain_acquire_list(f.list, nullptr));
    EXPECT_STREQ(fake_calls(), "+A !B -A");
}

TEST(chains_nest_as_resources)
{
    three_fakes f;
    const app_resource_t *inner[] = { &f.a.resource, &f.b.resource, nullptr };
    const app_resource_t pair = { "Pair", resource_chain_acquire, resource_chain_release, (void *)inner };
    const app_resource_t *outer[] = { &pair, &f.c.resource, nullptr };
    resource_error_t error = {};
    EXPECT_TRUE(resource_chain_acquire_list(outer, &error));
    resource_chain_release_list(outer);
    EXPECT_STREQ(fake_calls(), "+A +B +C -C -B -A");

    fake_calls_clear();
    f.c.refuse = true;
    EXPECT_FALSE(resource_chain_acquire_list(outer, &error));
    EXPECT_STREQ(fake_calls(), "+A +B !C -B -A");
    EXPECT_STREQ(error.message, "C couldn't start.");
}

#endif /* LIFECYCLE_HOST_TEST */
