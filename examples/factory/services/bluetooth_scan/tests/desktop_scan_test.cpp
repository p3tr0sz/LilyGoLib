#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  desktop_scan_test.cpp
 * @brief Host tests for the scan of the desktop, alone and with an app on the watch that takes the scanner over.
 */
#include "tools/host_test.h"

#include "fake_radio.h"
#include "services/bluetooth_scan/bluetooth_scan.h"
#include "services/bluetooth_scan/scan_and_wait.h"

#include <atomic>
#include <thread>

namespace {

typedef DesktopScanOutcome Outcome;

DesktopBluetoothDevice device(const char *address, int rssi)
{
    return { address, "", "", rssi, false, {} };
}

DesktopScanResult result(const DesktopBluetoothScan &scan)
{
    return scan.read([](const DesktopScanResult &result) { return result; });
}

/* What the web server's task does for POST /api/ble/scan, on a radio of the test. */
void scan_for_the_desktop(DesktopBluetoothScan &scan, BluetoothScanner &scanner, long long now)
{
    BluetoothScanSettings settings;
    settings.duration_ms = static_cast<uint32_t>(scan.seconds());
    std::vector<StoredReport> found;
    switch (scan_and_wait(scanner, settings, found)) {
    case WaitedScan::Complete:
        return scan.finish(std::vector<DesktopBluetoothDevice>(found.size()), now);
    case WaitedScan::TakenOver:
        return scan.stop();
    case WaitedScan::Failed:
        return scan.fail();
    }
}

}   // namespace

TEST(desktop_scan_runs_once_and_others_join)
{
    DesktopBluetoothScan scan;
    EXPECT_FALSE(result(scan).is_scanning);
    EXPECT_TRUE(result(scan).outcome == Outcome::None);
    EXPECT_TRUE(scan.begin(3));
    EXPECT_FALSE(scan.begin(9));
    EXPECT_EQ(scan.seconds(), 3);
    EXPECT_TRUE(result(scan).is_scanning);
    EXPECT_TRUE(result(scan).outcome == Outcome::None);
    scan.finish({}, 100);
    EXPECT_FALSE(result(scan).is_scanning);
    EXPECT_TRUE(result(scan).outcome == Outcome::Complete);
    EXPECT_EQ(result(scan).ended_at, 100);
    EXPECT_TRUE(result(scan).devices.empty());
    EXPECT_TRUE(scan.begin(9));
    EXPECT_EQ(scan.seconds(), 9);
}

TEST(desktop_scan_keeps_the_last_result_while_it_scans_again)
{
    DesktopBluetoothScan scan;
    scan.begin(5);
    scan.finish({ device("weak", -90), device("strong", -40), device("middle", -60) }, 100);
    scan.begin(5);
    const DesktopScanResult meanwhile = result(scan);
    EXPECT_TRUE(meanwhile.is_scanning);
    EXPECT_TRUE(meanwhile.outcome == Outcome::Complete);
    EXPECT_EQ(meanwhile.ended_at, 100);
    EXPECT_EQ(meanwhile.devices.size(), 3u);
    EXPECT_EQ(meanwhile.devices[0].address, "strong");
    EXPECT_EQ(meanwhile.devices[2].address, "weak");
    scan.finish({}, 200);
    EXPECT_EQ(result(scan).ended_at, 200);
    EXPECT_TRUE(result(scan).devices.empty());
}

static void expect_the_last_result_stays(void (DesktopBluetoothScan::*end_early)(), Outcome outcome)
{
    DesktopBluetoothScan scan;
    scan.begin(5);
    scan.finish({ device("before", -40) }, 100);
    scan.begin(5);
    (scan.*end_early)();
    EXPECT_FALSE(result(scan).is_scanning);
    EXPECT_TRUE(result(scan).outcome == outcome);
    EXPECT_EQ(result(scan).ended_at, 100);
    EXPECT_EQ(result(scan).devices.size(), 1u);
    EXPECT_TRUE(scan.begin(5));
}

TEST(desktop_scan_that_an_app_stops_keeps_the_last_result)
{
    expect_the_last_result_stays(&DesktopBluetoothScan::stop, Outcome::Stopped);
}

TEST(desktop_scan_that_fails_says_so_and_keeps_the_last_result)
{
    expect_the_last_result_stays(&DesktopBluetoothScan::fail, Outcome::Failed);
}

TEST(desktop_scan_that_fails_first_has_no_result_and_no_time)
{
    DesktopBluetoothScan scan;
    scan.begin(5);
    scan.fail();
    EXPECT_TRUE(result(scan).outcome == Outcome::Failed);
    EXPECT_EQ(result(scan).ended_at, 0);
    EXPECT_TRUE(result(scan).devices.empty());
}

TEST(desktop_scan_ends_when_the_app_opens_and_works_again_after_the_app_closes)
{
    DesktopBluetoothScan scan;
    FakeRadio radio;
    SharedScanner scanner(radio);
    FakeListener app;
    scan.begin(1);
    radio.during_start = [&] {
        radio.during_start = nullptr;               /* the app's own start goes on without the rest */
        radio.hear(1);
        std::thread([&] { EXPECT_TRUE(scanner.start(for_the_app(), app) == ScanStart::Started); }).detach();
    };
    scan_for_the_desktop(scan, scanner, 100);
    EXPECT_TRUE(result(scan).outcome == Outcome::Stopped);
    EXPECT_TRUE(result(scan).devices.empty());      /* what it heard until then is no result */

    scanner.stop(app);                              /* the app closes */
    EXPECT_TRUE(scan.begin(1));
    radio.during_start = [&] {
        radio.hear(1);
        radio.hear(2);
        radio.end();
    };
    scan_for_the_desktop(scan, scanner, 200);
    EXPECT_TRUE(result(scan).outcome == Outcome::Complete);
    EXPECT_EQ(result(scan).ended_at, 200);
    EXPECT_EQ(result(scan).devices.size(), 2u);
    EXPECT_FALSE(result(scan).is_scanning);
}

TEST(desktop_scan_runs_once_for_two_tasks_while_a_third_reads)
{
    DesktopBluetoothScan scan;
    std::atomic<int> running{ 0 };
    std::atomic<bool> overlapped{ false };
    const auto work = [&] {
        for (int i = 0; i < 200; i++) {
            if (!scan.begin(5)) continue;
            if (++running != 1) overlapped = true;
            running--;
            scan.finish({ device("a", -50) }, i + 1);
        }
    };
    std::thread first(work), second(work);
    for (int i = 0; i < 200; i++) EXPECT_TRUE(result(scan).devices.size() <= 1);
    first.join();
    second.join();
    EXPECT_FALSE(overlapped);
    EXPECT_FALSE(result(scan).is_scanning);
}

TEST(desktop_scan_is_the_same_object_for_everybody)
{
    EXPECT_TRUE(&desktop_bluetooth_scan() == &desktop_bluetooth_scan());
}

#endif /* LIFECYCLE_HOST_TEST */
