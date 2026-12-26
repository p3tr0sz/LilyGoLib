#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/application/scan_status.h"

#include "tools/host_test.h"

#include <string>

using namespace ble_scan;

static void expect_status(ScanStatus status, const char *text, Tone tone)
{
    const StatusLine line = status_line(status, 5, 3);
    EXPECT_STREQ(line.text, text);
    EXPECT_TRUE(line.tone == tone);
}

TEST(ble_status_says_what_it_always_said)
{
    expect_status(ScanStatus::Scanning, "Scanning...", Tone::Quiet);
    expect_status(ScanStatus::Found, "5 found, 3 named", Tone::Quiet);
    expect_status(ScanStatus::NoDevices, "Scan complete. No devices.", Tone::Warning);
    expect_status(ScanStatus::OnlyUnnamed, "Scan complete. Unnamed devices hidden.", Tone::Warning);
    expect_status(ScanStatus::BluetoothOff, "Bluetooth is off.", Tone::Error);
    expect_status(ScanStatus::Unavailable, "Scanner unavailable.", Tone::Error);
    expect_status(ScanStatus::FailedToStart, "Scan failed to start.", Tone::Error);
    expect_status(ScanStatus::Interrupted, "Scan interrupted.", Tone::Error);
    expect_status(ScanStatus::SettingsUpdated, "Scan settings updated.", Tone::Quiet);
    expect_status(ScanStatus::IntervalUpdated, "Scan interval updated.", Tone::Quiet);
    expect_status(ScanStatus::AutoRefreshOn, "Auto refresh on.", Tone::Quiet);
    expect_status(ScanStatus::AutoRefreshOff, "Auto refresh off.", Tone::Quiet);
    expect_status(ScanStatus::Ready, "Ready.", Tone::Quiet);
    expect_status(ScanStatus::NamedOnly, "Showing named devices only.", Tone::Quiet);
    expect_status(ScanStatus::AllDevices, "Showing all devices.", Tone::Quiet);
    expect_status(ScanStatus::NotInThisBuild, "Bluetooth scanning isn't in this build", Tone::Warning);
    expect_status(ScanStatus::DemoScan, "Demo scan ready.", Tone::Good);
    expect_status(ScanStatus::DemoCleared, "Demo list cleared.", Tone::Quiet);
    expect_status(static_cast<ScanStatus>(200), "", Tone::Quiet);
}

TEST(ble_scan_line_while_scanning_has_the_mode_and_the_interval)
{
    ScanOptions options;
    ScanLine line;
    write_running(options, line);
    EXPECT_STREQ(line, "4s active scan / 30s period");
    options.is_active = false;
    options.every = ScanEvery::Seconds60;
    write_running(options, line);
    EXPECT_STREQ(line, "4s passive scan / 60s period");
}

TEST(ble_scan_line_while_waiting_counts_down_or_names_the_mode)
{
    ScanOptions options;
    ScanPlan plan;
    ScanLine line;
    write_waiting(options, plan, 1000, line);
    EXPECT_STREQ(line, "4s active scan");
    options.is_active = false;
    write_waiting(options, plan, 1000, line);
    EXPECT_STREQ(line, "4s passive scan");
    plan.scan_in(1000, 30000);
    write_waiting(options, plan, 1500, line);
    EXPECT_STREQ(line, "Next scan in 30s");
    write_waiting(options, plan, 31000, line);
    EXPECT_STREQ(line, "Next scan in 0s");
    write_retry(plan, 1000, line);
    EXPECT_STREQ(line, "Retry in 30s");
}
#endif
