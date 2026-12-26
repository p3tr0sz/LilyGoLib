#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/application/desktop_scan.h"

#include "tools/host_test.h"

#include <atomic>
#include <thread>

using namespace ble_scan;

static DesktopDevice device(const char *address, int rssi)
{
    return { address, "", "", rssi, false, {} };
}

static bool says(const DesktopScan &scan, const char *text)
{
    return scan.report().find(text) != std::string::npos;
}

TEST(ble_desktop_scan_runs_once_and_others_join)
{
    DesktopScan scan;
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"outcome\":null,\"ts\":null"));
    EXPECT_TRUE(scan.begin(3));
    EXPECT_FALSE(scan.begin(9));
    EXPECT_EQ(scan.seconds(), 3);
    EXPECT_TRUE(says(scan, "\"scanning\":true,\"outcome\":null,\"ts\":null"));
    scan.finish({}, 100);
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"outcome\":\"complete\",\"ts\":100,\"devices\":[]"));
    EXPECT_TRUE(scan.begin(9));
    EXPECT_EQ(scan.seconds(), 9);
}

TEST(ble_desktop_scan_keeps_the_last_result_while_it_scans_again)
{
    DesktopScan scan;
    scan.begin(5);
    scan.finish({ device("weak", -90), device("strong", -40), device("middle", -60) }, 100);
    scan.begin(5);
    const std::string report = scan.report();
    EXPECT_TRUE(report.find("\"scanning\":true,\"outcome\":\"complete\",\"ts\":100") != std::string::npos);
    EXPECT_TRUE(report.find("strong") < report.find("middle"));
    EXPECT_TRUE(report.find("middle") < report.find("weak"));
    scan.finish({}, 200);
    EXPECT_TRUE(says(scan, "\"outcome\":\"complete\",\"ts\":200,\"devices\":[]"));
}

static void expect_the_last_result_stays(void (DesktopScan::*end_early)(), const char *outcome)
{
    DesktopScan scan;
    scan.begin(5);
    scan.finish({ device("before", -40) }, 100);
    scan.begin(5);
    (scan.*end_early)();
    EXPECT_TRUE(says(scan, (std::string("\"scanning\":false,\"outcome\":\"") + outcome + "\",\"ts\":100").c_str()));
    EXPECT_TRUE(says(scan, "before"));
    EXPECT_TRUE(scan.begin(5));
    scan.finish({}, 200);
    EXPECT_TRUE(says(scan, "\"outcome\":\"complete\",\"ts\":200,\"devices\":[]"));
}

TEST(ble_desktop_scan_that_an_app_stops_keeps_the_last_result)
{
    expect_the_last_result_stays(&DesktopScan::stop, "stopped");
}

TEST(ble_desktop_scan_that_fails_says_so_and_keeps_the_last_result)
{
    expect_the_last_result_stays(&DesktopScan::fail, "failed");
}

TEST(ble_desktop_scan_that_fails_first_has_no_result_and_no_time)
{
    DesktopScan scan;
    scan.begin(5);
    scan.fail();
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"outcome\":\"failed\",\"ts\":null,\"devices\":[]"));
}

TEST(ble_desktop_scan_runs_once_for_two_tasks_while_a_third_reads)
{
    DesktopScan scan;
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
    for (int i = 0; i < 200; i++) EXPECT_TRUE(says(scan, "\"scanning\":"));
    first.join();
    second.join();
    EXPECT_FALSE(overlapped);
    EXPECT_TRUE(says(scan, "\"scanning\":false"));
}
#endif
