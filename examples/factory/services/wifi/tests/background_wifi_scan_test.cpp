#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_wifi_scan_test.cpp
 * @brief Host tests for Wi-Fi scans in the background while an app pauses them. The test is the UI thread inside its
 *        loop, so it holds the board lock. Also run under the thread sanitizer.
 */
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include "fake_wifi_scan.h"
#include "services/background_scans/background_scans.h"
#include "services/board/board_lock.h"
#include "services/wifi/background_wifi_scan.h"

#include <thread>

namespace {

struct InsideTheLoop {
    InsideTheLoop() { board_lock_take(); }
    ~InsideTheLoop() { board_lock_give(); background_scans_resume(); }
};

struct Bench {
    FakeWifiScan radio;
    SharedWifiScan shared{ radio, radio };
    std::vector<WifiNetwork> found = { network_of("from before", -10) };
    WifiScanEnd end = WifiScanEnd::Failed;

    void scan() { end = background_wifi_scan(shared, found); }
};

void wait_for_the_pause()
{
    while (!background_scans_are_paused()) std::this_thread::yield();
}

}   // namespace

TEST(background_wifi_scan_does_not_start_while_an_app_pauses_the_scans)
{
    const InsideTheLoop ui_thread;
    Bench bench;
    EXPECT_TRUE(background_scans_pause());
    bench.scan();
    EXPECT_TRUE(bench.end == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.found.empty());
    EXPECT_EQ(bench.radio.log, "");
    background_scans_resume();
    bench.scan();
    EXPECT_TRUE(bench.end == WifiScanEnd::Complete);
    EXPECT_EQ(bench.found.size(), 2u);
}

TEST(background_wifi_scan_ends_when_an_app_pauses_the_scans)
{
    const InsideTheLoop ui_thread;
    Bench bench;
    Gate is_scanning;
    bench.radio.ends = false;
    bench.radio.on_sleep = [&] {
        is_scanning.open();
        wait_for_the_pause();
        bench.radio.time = std::chrono::milliseconds(0);        /* its time is not up */
    };
    std::thread desktop([&] { bench.scan(); });
    is_scanning.wait();
    EXPECT_TRUE(background_scans_pause());
    EXPECT_FALSE(bench.radio.is_scanning());
    desktop.join();
    EXPECT_TRUE(bench.end == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.found.empty());
}

TEST(background_wifi_scan_that_is_paused_right_at_its_end_is_stopped_and_its_networks_do_not_count)
{
    const InsideTheLoop ui_thread;
    Bench bench;
    Gate has_ended;
    bench.radio.on_take = [&] {
        has_ended.open();
        wait_for_the_pause();
    };
    std::thread desktop([&] { bench.scan(); });
    has_ended.wait();
    EXPECT_TRUE(background_scans_pause());
    desktop.join();
    EXPECT_TRUE(bench.end == WifiScanEnd::Stopped);
    EXPECT_TRUE(bench.found.empty());
}

#endif /* LIFECYCLE_HOST_TEST */
