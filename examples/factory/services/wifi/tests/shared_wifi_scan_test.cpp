#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_wifi_scan_test.cpp
 * @brief Host tests for two Wi-Fi scans at once: they share the radio's one. Also run under the thread sanitizer.
 */
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include "core/memory/tests/allocation_control.h"
#include "fake_wifi_scan.h"
#include "services/wifi/shared_wifi_scan.h"

#include <thread>

namespace {

const WifiScanHasToEnd NEVER = [] { return false; };

/* The first task scans, and its scan does not end before the second one waits for it. */
struct TwoTasks {
    FakeWifiScan radio;
    SharedWifiScan shared{ radio, radio };
    Gate is_scanning, is_joined;
    std::vector<WifiNetwork> first, second;
    WifiScanEnd first_end = WifiScanEnd::Stopped, second_end = WifiScanEnd::Stopped;

    void run(const WifiScanHasToEnd &second_has_to_end = NEVER)
    {
        radio.on_sleep = [this] {
            is_scanning.open();
            is_joined.wait();
        };
        std::thread one([this] { first_end = shared.scan(first, NEVER); });
        is_scanning.wait();
        std::thread two([&] {
            second_end = shared.scan(second, [&] {
                is_joined.open();           /* asked with the lock held, so the first cannot end before the wait */
                return second_has_to_end();
            });
        });
        one.join();
        two.join();
    }
};

}   // namespace

TEST(two_wifi_scans_at_once_are_one_and_both_get_the_networks)
{
    TwoTasks tasks;
    tasks.run();
    EXPECT_TRUE(tasks.first_end == WifiScanEnd::Complete);
    EXPECT_TRUE(tasks.second_end == WifiScanEnd::Complete);
    EXPECT_EQ(tasks.first.size(), 2u);
    EXPECT_EQ(tasks.second.size(), 2u);
    EXPECT_EQ(tasks.radio.log, "start take forget ");
}

TEST(two_wifi_scans_at_once_fail_together)
{
    TwoTasks tasks;
    tasks.radio.how = RadioScan::Interrupted;
    tasks.run();
    EXPECT_TRUE(tasks.first_end == WifiScanEnd::Failed);
    EXPECT_TRUE(tasks.second_end == WifiScanEnd::Failed);
    EXPECT_TRUE(tasks.second.empty());
}

TEST(wifi_scan_that_waits_for_another_ends_when_it_has_to_and_the_other_goes_on)
{
    TwoTasks tasks;
    tasks.run([] { return true; });
    EXPECT_TRUE(tasks.second_end == WifiScanEnd::Stopped);
    EXPECT_TRUE(tasks.second.empty());
    EXPECT_TRUE(tasks.first_end == WifiScanEnd::Complete);
}

TEST(wifi_scans_one_after_the_other_each_use_the_radio)
{
    FakeWifiScan radio;
    SharedWifiScan shared(radio, radio);
    std::vector<WifiNetwork> found;
    EXPECT_TRUE(shared.scan(found, NEVER) == WifiScanEnd::Complete);
    EXPECT_TRUE(shared.scan(found, NEVER) == WifiScanEnd::Complete);
    EXPECT_EQ(found.size(), 2u);
    EXPECT_EQ(radio.log, "start take forget start take forget ");
}

TEST(wifi_scan_without_memory_for_its_networks_has_failed_and_the_next_one_works)
{
    FakeWifiScan radio;
    radio.log.reserve(200);
    SharedWifiScan shared(radio, radio);
    std::vector<WifiNetwork> found;
    WifiScanEnd end;
    {
        const NoMemory no_memory;
        end = shared.scan(found, NEVER);
    }
    EXPECT_TRUE(end == WifiScanEnd::Failed);
    EXPECT_TRUE(found.empty());
    EXPECT_TRUE(shared.scan(found, NEVER) == WifiScanEnd::Complete);
}

#endif /* LIFECYCLE_HOST_TEST */
