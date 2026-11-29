#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_stop_first.cpp
 * @brief Host tests for stop_first: it goes ahead while nobody holds what the next parts need,
 *        refuses naming the holder otherwise, and in a chain in front of a gate's hush it keeps
 *        the gate running (the shape of wifi_yields_to_bluetooth).
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

#include "../lifecycle/resource_chain.h"
#include "../lifecycle/stop_first.h"

static const char *s_holder = nullptr;
static const char *test_holder(void) { return s_holder; }
static const stop_first_t s_check = { test_holder };
static const app_resource_t s_tools_stopped = { "Wi-Fi tools", stop_first_acquire, stop_first_release,
                                                (void *)&s_check };

TEST(goes_ahead_while_nobody_holds_it)
{
    s_holder = nullptr;
    resource_error_t error = {};
    EXPECT_TRUE(s_tools_stopped.acquire(&s_tools_stopped, &error));
    EXPECT_STREQ(error.message, "");
    s_tools_stopped.release(&s_tools_stopped);       /* nothing to give back */
}

TEST(an_empty_holder_name_counts_as_nobody)
{
    s_holder = "";
    resource_error_t error = {};
    EXPECT_TRUE(s_tools_stopped.acquire(&s_tools_stopped, &error));
    s_holder = nullptr;
}

TEST(refuses_naming_who_has_to_stop)
{
    s_holder = "Wi-Fi Sniffer";
    resource_error_t error = {};
    EXPECT_FALSE(s_tools_stopped.acquire(&s_tools_stopped, &error));
    EXPECT_STREQ(error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_FALSE(s_tools_stopped.acquire(&s_tools_stopped, nullptr));   /* no error to fill: still refused */
    s_holder = nullptr;
}

/* The policy's shape: [the check, the gate's hush], as wifi_yields_to_bluetooth composes it. */
struct yield_chain : gated_fake {
    app_resource_t hushed;
    const app_resource_t *parts[3];
    app_resource_t yields;

    yield_chain()
    {
        hushed = { "Bluetooth", resource_gate_hush_acquire, resource_gate_hush_release, &gate };
        parts[0] = &s_tools_stopped;
        parts[1] = &hushed;
        parts[2] = nullptr;
        yields = { "Wi-Fi", resource_chain_acquire, resource_chain_release, (void *)parts };
        resource_gate_want(&gate, &error);
        fake_calls_clear();
    }
};

TEST(in_front_of_a_hush_it_lets_the_hush_pause_the_gate_until_released)
{
    s_holder = nullptr;
    yield_chain f;
    EXPECT_TRUE(f.yields.acquire(&f.yields, &f.error));
    EXPECT_STREQ(fake_calls(), "-R");
    EXPECT_STREQ(resource_gate_hushed_by(&f.gate), "Bluetooth");
    f.yields.release(&f.yields);
    EXPECT_STREQ(fake_calls(), "-R +R");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_EQ(resource_gate_hushes(&f.gate), 0);
}

TEST(while_a_holder_runs_the_gate_keeps_running)
{
    s_holder = "Evil Portal";
    yield_chain f;
    EXPECT_FALSE(f.yields.acquire(&f.yields, &f.error));
    EXPECT_STREQ(f.error.message, "Stop Evil Portal first.");
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_EQ(resource_gate_hushes(&f.gate), 0);
    s_holder = nullptr;
}

#endif /* LIFECYCLE_HOST_TEST */
