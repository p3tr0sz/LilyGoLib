#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_gate_wants_gate.cpp
 * @brief Host tests for a gate whose runner wants a second gate, as Wi-Fi wants the web desktop's link: the link runs
 *        only while Wi-Fi does, each can be paused alone, and a link that does not start leaves Wi-Fi up.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"
#include "lifecycle_test_platform.h"

#include "../lifecycle/resource_chain.h"
#include "../lifecycle/resource_gate.h"

namespace {

struct Network {
    Network()
    {
        fake_init(&radio, "Radio");
        fake_init(&server, "Link");
        fake_calls_clear();
        test_platform_clear_log();
        resource_gate_want(&wifi, &error);
        EXPECT_STREQ(fake_calls(), "+Radio +Link");
        fake_calls_clear();
    }

    fake_resource_t radio, server;
    resource_gate_t link = RESOURCE_GATE_INIT(&server.resource);
    app_resource_t link_wanted = { "Link", resource_gate_want_acquire, resource_gate_want_release, &link };
    const app_resource_t *parts[3] = { &radio.resource, &link_wanted, nullptr };
    app_resource_t runner = { "Wi-Fi", resource_chain_acquire, resource_chain_release, parts };
    resource_gate_t wifi = RESOURCE_GATE_INIT(&runner);
    resource_error_t error = {};
};

}  // namespace

TEST(link_goes_before_the_radio_and_comes_back_after_it)
{
    Network n;
    resource_gate_hush(&n.wifi, "Bluetooth", &n.error);
    EXPECT_STREQ(fake_calls(), "-Link -Radio");
    resource_gate_unhush(&n.wifi, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "-Link -Radio +Radio +Link");
}

TEST(link_paused_alone_leaves_the_radio_on)
{
    Network n;
    resource_gate_hush(&n.link, "the open app", &n.error);
    EXPECT_STREQ(fake_calls(), "-Link");
    EXPECT_TRUE(resource_gate_running(&n.wifi));
    resource_gate_unhush(&n.link, "the open app");
    EXPECT_STREQ(fake_calls(), "-Link +Link");
}

TEST(both_paused_come_back_in_reverse)
{
    Network n;
    resource_gate_hush(&n.link, "the open app", &n.error);
    resource_gate_hush(&n.wifi, "Bluetooth", &n.error);
    resource_gate_unhush(&n.wifi, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "-Link -Radio +Radio");              /* the link still waits */
    resource_gate_unhush(&n.link, "the open app");
    EXPECT_STREQ(fake_calls(), "-Link -Radio +Radio +Link");
}

TEST(wifi_switched_off_while_the_link_is_paused_keeps_the_link_down)
{
    Network n;
    resource_gate_hush(&n.link, "the open app", &n.error);
    resource_gate_unwant(&n.wifi);
    resource_gate_unhush(&n.link, "the open app");
    EXPECT_STREQ(fake_calls(), "-Link -Radio");
    EXPECT_EQ(n.link.wanted, 0);
}

TEST(link_that_does_not_start_leaves_wifi_up_and_is_tried_again)
{
    Network n;
    n.server.refuse = true;
    resource_gate_hush(&n.wifi, "Bluetooth", &n.error);
    resource_gate_unhush(&n.wifi, "Bluetooth");
    EXPECT_TRUE(resource_gate_running(&n.wifi));
    EXPECT_FALSE(resource_gate_running(&n.link));
    n.server.refuse = false;
    fake_calls_clear();
    for (uint32_t now = 0; now <= RESOURCE_GATE_RETRY_MS; now += RESOURCE_GATE_RETRY_MS) {
        resource_gate_retry(&n.wifi, now);
        resource_gate_retry(&n.link, now);
    }
    EXPECT_STREQ(fake_calls(), "+Link");
}

#endif /* LIFECYCLE_HOST_TEST */
