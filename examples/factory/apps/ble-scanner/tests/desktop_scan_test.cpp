#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scanner/application/desktop_scan.h"

#include "tools/host_test.h"

#include <atomic>
#include <thread>

using namespace ble_scanner;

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
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"ts\":null"));
    EXPECT_TRUE(scan.begin(3));
    EXPECT_FALSE(scan.begin(9));
    EXPECT_EQ(scan.seconds(), 3);
    EXPECT_TRUE(says(scan, "\"scanning\":true,\"ts\":null"));
    scan.finish({}, 100);
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"ts\":100,\"devices\":[]"));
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
    EXPECT_TRUE(report.find("\"scanning\":true,\"ts\":100") != std::string::npos);
    EXPECT_TRUE(report.find("strong") < report.find("middle"));
    EXPECT_TRUE(report.find("middle") < report.find("weak"));
    scan.finish({}, 200);                                       /* also what a scan that failed leaves */
    EXPECT_TRUE(says(scan, "\"ts\":200,\"devices\":[]"));
}

TEST(ble_desktop_scan_that_gives_up_keeps_the_last_result)
{
    DesktopScan scan;
    scan.begin(5);
    scan.finish({ device("before", -40) }, 100);
    scan.begin(5);
    scan.give_up();
    EXPECT_TRUE(says(scan, "\"scanning\":false,\"ts\":100"));
    EXPECT_TRUE(says(scan, "before"));
    EXPECT_TRUE(scan.begin(5));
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
