#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_wifi_yields_to_bluetooth.cpp
 * @brief Host tests for the chain a Bluetooth app takes, with the real chain and gate and fakes behind them: "requests"
 *        for the web server's, "wifi" for the radio.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/resources/wifi_resource.h"
#include "../lifecycle/resources/wifi_runner.h"
#include "../web_tools.h"

namespace {

fake_resource_t s_requests, s_wifi;
const char *s_wifi_tool;

bool requests_end(const app_resource_t *, resource_error_t *error)
{
    return s_requests.resource.acquire(&s_requests.resource, error);
}

void requests_allow(const app_resource_t *)
{
    s_requests.resource.release(&s_requests.resource);
}

struct WatchOnWifi {
    WatchOnWifi()
    {
        fake_init(&s_requests, "requests");
        fake_init(&s_wifi, "wifi");
        s_wifi_tool = nullptr;
        wifi_gate = RESOURCE_GATE_INIT(&s_wifi.resource);
        EXPECT_TRUE(resource_gate_want(&wifi_gate, &error));
        fake_calls_clear();
    }
    ~WatchOnWifi() { resource_gate_unwant(&wifi_gate); }

    bool opens_bluetooth_app() { return wifi_yields_to_bluetooth.acquire(&wifi_yields_to_bluetooth, &error); }
    void closes_bluetooth_app() { wifi_yields_to_bluetooth.release(&wifi_yields_to_bluetooth); }

    resource_error_t error = {};
};

}  // namespace

resource_gate_t wifi_gate;
const app_resource_t web_requests_ended = { "Web desktop requests", requests_end, requests_allow, nullptr };

const char *tools_wifi_owner(void)
{
    return s_wifi_tool;
}

TEST(wifi_goes_off_for_bluetooth_only_after_the_requests_have_ended_and_comes_back_before_new_ones_are_allowed)
{
    WatchOnWifi watch;
    EXPECT_TRUE(watch.opens_bluetooth_app());
    EXPECT_STREQ(fake_calls(), "+requests -wifi");
    fake_calls_clear();
    watch.closes_bluetooth_app();
    EXPECT_STREQ(fake_calls(), "+wifi -requests");
}

TEST(wifi_stays_on_when_a_request_does_not_end_and_bluetooth_says_why)
{
    WatchOnWifi watch;
    s_requests.refuse = true;
    s_requests.refusal = "The web desktop is busy. Try again.";
    EXPECT_FALSE(watch.opens_bluetooth_app());
    EXPECT_STREQ(watch.error.message, "The web desktop is busy. Try again.");
    EXPECT_STREQ(fake_calls(), "!requests");
    EXPECT_TRUE(resource_gate_running(&wifi_gate));
}

TEST(requests_go_on_while_a_wifi_tool_keeps_bluetooth_away)
{
    WatchOnWifi watch;
    s_wifi_tool = "Wi-Fi Sniffer";
    EXPECT_FALSE(watch.opens_bluetooth_app());
    EXPECT_STREQ(watch.error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_STREQ(fake_calls(), "");
}

TEST(new_requests_are_allowed_again_when_an_app_needs_wifi)
{
    WatchOnWifi watch;
    EXPECT_TRUE(resource_gate_require(&wifi_gate, &watch.error));
    EXPECT_FALSE(watch.opens_bluetooth_app());
    EXPECT_STREQ(fake_calls(), "+requests -requests");
    EXPECT_TRUE(resource_gate_running(&wifi_gate));
    resource_gate_unrequire(&wifi_gate);
}

#endif /* LIFECYCLE_HOST_TEST */
