#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_pause_log.cpp
 * @brief Host tests for pause_log: a pause and its end are one line each, and other stops say nothing.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

#include "../lifecycle/open_app_lease.h"
#include "../lifecycle/pause_log.h"
#include "../lifecycle/resource_chain.h"

namespace {

/* A gate whose runner is [R, the log], as the runners of Wi-Fi and of the web desktop's link are. */
struct LoggedGate {
    LoggedGate()
    {
        fake_init(&part, "R");
        fake_calls_clear();
        test_platform_clear_log();
        EXPECT_TRUE(resource_gate_want(&gate, &error));
    }
    ~LoggedGate() { open_app_lease_return(); }

    fake_resource_t part;
    PauseLog log = { "wifi", &gate, "" };
    app_resource_t logged = { "log", pause_log_back, pause_log_stopping, &log };
    const app_resource_t *parts[3] = { &part.resource, &logged, nullptr };
    app_resource_t runner = { "Wi-Fi", resource_chain_acquire, resource_chain_release, parts };
    resource_gate_t gate = RESOURCE_GATE_INIT(&runner);
    resource_error_t error = {};
};

}  // namespace

TEST(pause_log_names_the_app_and_says_when_it_is_back)
{
    LoggedGate f;
    EXPECT_STREQ(test_platform_log(), "");                      /* a start that follows no pause */
    open_app_lease_take("BLE Scanner", nullptr, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    EXPECT_STREQ(test_platform_log(), "wifi: paused for 'BLE Scanner' (Bluetooth)\n");
    test_platform_clear_log();
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_STREQ(test_platform_log(), "wifi: back after 'BLE Scanner'\n");
    resource_gate_unwant(&f.gate);
    resource_gate_want(&f.gate, &f.error);
    EXPECT_STREQ(test_platform_log(), "wifi: back after 'BLE Scanner'\n");      /* told once */
}

TEST(pause_log_without_an_app_names_the_holder)
{
    LoggedGate f;
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    EXPECT_STREQ(test_platform_log(), "wifi: paused for 'Bluetooth' (Bluetooth)\n");
}

TEST(pause_log_says_nothing_when_nobody_wants_it_any_more)
{
    LoggedGate f;
    resource_gate_unwant(&f.gate);
    resource_gate_want(&f.gate, &f.error);
    EXPECT_STREQ(fake_calls(), "+R -R +R");
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(pause_log_tells_the_return_also_when_it_comes_late)
{
    LoggedGate f;
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    f.part.refuse = true;
    resource_gate_unhush(&f.gate, "Bluetooth");
    f.part.refuse = false;
    test_platform_clear_log();
    resource_gate_retry(&f.gate, 0);
    resource_gate_retry(&f.gate, RESOURCE_GATE_RETRY_MS);
    EXPECT_STREQ(test_platform_log(), "wifi: back after 'Bluetooth'\nWi-Fi is back.\n");
}

#endif /* LIFECYCLE_HOST_TEST */
