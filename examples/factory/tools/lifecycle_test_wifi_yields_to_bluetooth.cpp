#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_wifi_yields_to_bluetooth.cpp
 * @brief Host tests for the chain a Bluetooth app takes, with the real chain and gate and fakes behind them: "question"
 *        and "requests" for the web server (it ends them and stops), "told" for the message to the desktop, "wifi" for
 *        the radio.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/resources/pause_messages.h"
#include "../lifecycle/resources/web_link_gate.h"
#include "../lifecycle/resources/wifi_other_users.h"
#include "../lifecycle/resources/wifi_resource.h"
#include "../lifecycle/resources/wifi_runner.h"

namespace {

fake_resource_t s_question, s_told, s_requests, s_wifi;
const char *s_wifi_tool;
bool s_link_goes_with_wifi;

/* For the resources of web_link_gate.cpp: `context` is the fake that stands in. */
bool acquire_fake(const app_resource_t *self, resource_error_t *error)
{
    const auto *fake = static_cast<const fake_resource_t *>(self->context);
    return fake->resource.acquire(&fake->resource, error);
}

void release_fake(const app_resource_t *self)
{
    const auto *fake = static_cast<const fake_resource_t *>(self->context);
    fake->resource.release(&fake->resource);
}

struct WatchOnWifi {
    WatchOnWifi()
    {
        fake_init(&s_question, "question");
        fake_init(&s_told, "told");
        fake_init(&s_requests, "requests");
        fake_init(&s_wifi, "wifi");
        s_wifi_tool = nullptr;
        s_link_goes_with_wifi = true;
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
const app_resource_t web_link_may_drop = { "Web desktop requests", acquire_fake, release_fake, &s_question };
const app_resource_t web_link_dropped = { "Web desktop requests", acquire_fake, release_fake, &s_requests };

bool web_link_goes_with_wifi(void)
{
    return s_link_goes_with_wifi;
}

void tell_desktop_wifi_pauses(const char *by)
{
    EXPECT_STREQ(by, "Bluetooth");
    s_told.resource.acquire(&s_told.resource, nullptr);
}

const char *tools_wifi_owner(void)
{
    return s_wifi_tool;
}

TEST(wifi_goes_off_for_bluetooth_only_after_the_requests_have_ended_and_comes_back_before_new_ones_are_allowed)
{
    WatchOnWifi watch;
    EXPECT_TRUE(watch.opens_bluetooth_app());
    EXPECT_STREQ(fake_calls(), "+question +told +requests -wifi");
    fake_calls_clear();
    watch.closes_bluetooth_app();
    EXPECT_STREQ(fake_calls(), "+wifi -requests -question");
}

/* As in the simulator, whose server serves the tests on. */
TEST(requests_go_on_where_the_desktop_does_not_need_the_watchs_wifi)
{
    WatchOnWifi watch;
    s_link_goes_with_wifi = false;
    EXPECT_TRUE(watch.opens_bluetooth_app());
    EXPECT_STREQ(fake_calls(), "+question +told -wifi");
    watch.closes_bluetooth_app();
}

TEST(wifi_stays_on_when_a_request_does_not_end_and_bluetooth_says_why)
{
    WatchOnWifi watch;
    s_requests.refuse = true;
    s_requests.refusal = "The web desktop is busy. Try again.";
    EXPECT_FALSE(watch.opens_bluetooth_app());
    EXPECT_STREQ(watch.error.message, "The web desktop is busy. Try again.");
    EXPECT_STREQ(fake_calls(), "+question +told !requests -question");
    EXPECT_TRUE(resource_gate_running(&wifi_gate));
}

TEST(desktop_hears_nothing_of_a_pause_that_a_firmware_update_does_not_allow)
{
    WatchOnWifi watch;
    s_question.refuse = true;
    s_question.refusal = "A firmware update is being written.";
    EXPECT_FALSE(watch.opens_bluetooth_app());
    EXPECT_STREQ(watch.error.message, "A firmware update is being written.");
    EXPECT_STREQ(fake_calls(), "!question");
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
    EXPECT_STREQ(fake_calls(), "+question +told +requests -requests -question");
    EXPECT_TRUE(resource_gate_running(&wifi_gate));
    resource_gate_unrequire(&wifi_gate);
}

#endif /* LIFECYCLE_HOST_TEST */
