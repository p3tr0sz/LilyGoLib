#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scanner_test.cpp
 * @brief When the scanner scans, and what it says about it.
 */
#include "scanner_fixture.h"

#include "tools/host_test.h"

using namespace ble_scan;

TEST(ble_scanner_scans_when_it_opens)
{
    OpenScanner open;
    EXPECT_TRUE(open.scanner->is_scanning());
    EXPECT_EQ(open.status(), "Scanning...");
    EXPECT_EQ(open.line(), "4s active scan / 30s period");
    EXPECT_EQ(open.scanner->shown().count, 0u);
    const BluetoothScanSettings &settings = open.bluetooth.settings;
    EXPECT_TRUE(settings.who == ScanFor::OpenApp);
    EXPECT_TRUE(settings.mode == ScanMode::Active);
    EXPECT_EQ(settings.listening_ms, 100);
    EXPECT_EQ(settings.answer_ms, 650);
    EXPECT_EQ(settings.most_devices, 48);
    EXPECT_EQ(settings.duration_ms, 4000u);
}

TEST(ble_scanner_opens_with_the_kept_options)
{
    ScanOptions kept;
    kept.is_active = false;
    kept.every = ScanEvery::Seconds15;
    OpenScanner open(kept);
    EXPECT_EQ(open.line(), "4s passive scan / 15s period");
    EXPECT_TRUE(open.bluetooth.settings.mode == ScanMode::Passive);
    EXPECT_EQ(open.bluetooth.settings.listening_ms, 60);
    EXPECT_EQ(open.bluetooth.settings.answer_ms, 0);
}

TEST(ble_scanner_scans_again_30_seconds_after_the_end)
{
    OpenScanner open;
    open.finish_scan();
    EXPECT_FALSE(open.scanner->is_scanning());
    EXPECT_EQ(open.line(), "Next scan in 30s");
    open.run(29500);
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.line(), "Next scan in 1s");
    open.run(500);
    EXPECT_EQ(open.starts(), 2u);
    EXPECT_EQ(open.status(), "Scanning...");
}

TEST(ble_scanner_counts_from_the_end_and_not_from_the_tick_that_saw_it)
{
    OpenScanner open;
    open.bluetooth.end();
    open.run(500);
    EXPECT_EQ(open.line(), "Next scan in 30s");
    open.run(500);
    EXPECT_EQ(open.line(), "Next scan in 29s");
}

TEST(ble_scanner_says_what_a_scan_found)
{
    OpenScanner open;
    open.finish_scan();
    EXPECT_EQ(open.status(), "Scan complete. No devices.");
    open.scanner->scan_now();
    open.bluetooth.hear(1);
    open.finish_scan();
    EXPECT_EQ(open.status(), "Scan complete. Unnamed devices hidden.");
    open.scanner->scan_now();
    open.bluetooth.hear(2, "Lamp");
    open.finish_scan();
    EXPECT_EQ(open.status(), "2 found, 1 named");
}

TEST(ble_scanner_keeps_the_numbers_of_the_end_while_devices_go)
{
    OpenScanner open(without_auto_refresh());
    open.bluetooth.hear(1, "Lamp");
    open.finish_scan();
    open.run(60000);
    EXPECT_EQ(open.scanner->shown().all_count, 0u);
    EXPECT_EQ(open.status(), "1 found, 1 named");
}

TEST(ble_scanner_shows_devices_while_it_scans)
{
    OpenScanner open;
    open.bluetooth.hear(1, "Lamp");
    EXPECT_EQ(open.scanner->shown().count, 0u);
    open.run(500);
    EXPECT_EQ(open.scanner->shown().count, 1u);
    EXPECT_STREQ(open.scanner->shown().devices[0].name, "Lamp");
    EXPECT_EQ(open.scanner->shown().devices[0].scans_heard_in, 1u);
}

TEST(ble_scanner_counts_the_scans_that_heard_a_device)
{
    OpenScanner open;
    for (int scan = 0; scan < 3; scan++) {
        if (scan > 0) open.scanner->scan_now();
        if (scan != 1) open.bluetooth.hear(1, "Lamp");
        open.finish_scan();
    }
    EXPECT_EQ(open.scanner->shown().count, 1u);
    EXPECT_EQ(open.scanner->shown().devices[0].scans_heard_in, 2u);
}

TEST(ble_scanner_hears_an_end_that_comes_before_start_returns)
{
    OpenScanner open;
    open.bluetooth.during_start = [&] { open.bluetooth.end(); };
    open.scanner->scan_now();
    EXPECT_TRUE(open.scanner->is_scanning());
    open.run(500);
    EXPECT_FALSE(open.scanner->is_scanning());
    EXPECT_EQ(open.line(), "Next scan in 30s");
}

/* The end is already here, but no tick has seen it. */
TEST(ble_scanner_does_not_take_an_old_end_for_that_of_a_new_scan)
{
    OpenScanner open;
    open.bluetooth.end();
    open.scanner->scan_now();
    open.run(500);
    EXPECT_TRUE(open.scanner->is_scanning());
    EXPECT_EQ(open.status(), "Scanning...");
}

TEST(ble_scanner_goes_on_when_the_end_never_comes)
{
    OpenScanner open;
    open.run(7000);
    EXPECT_TRUE(open.scanner->is_scanning());
    open.run(500);
    EXPECT_FALSE(open.scanner->is_scanning());
    EXPECT_FALSE(open.bluetooth.is_scanning());
    EXPECT_EQ(open.status(), "Scan interrupted.");
    EXPECT_EQ(open.line(), "Next scan in 30s");
}

TEST(ble_scanner_scans_now_also_while_it_scans)
{
    OpenScanner open;
    open.run(2000);
    open.scanner->scan_now();
    EXPECT_EQ(open.bluetooth.log, "start stop start ");
    EXPECT_TRUE(open.scanner->is_scanning());
    open.finish_scan();
    open.scanner->scan_now();
    EXPECT_EQ(open.starts(), 3u);
    open.run(500);
    EXPECT_EQ(open.line(), "4s active scan / 30s period");
}

TEST(ble_scanner_tries_again_when_a_start_fails)
{
    OpenScanner open(ScanOptions(), ScanStart::Failed);
    EXPECT_EQ(open.status(), "Scan failed to start.");
    EXPECT_TRUE(open.scanner->status().tone == Tone::Error);
    EXPECT_EQ(open.line(), "Retry in 30s");
    open.run(500);
    EXPECT_EQ(open.line(), "Next scan in 30s");
    open.bluetooth.result = ScanStart::Started;
    open.run(29500);
    EXPECT_TRUE(open.scanner->is_scanning());
    EXPECT_EQ(open.status(), "Scanning...");
}

TEST(ble_scanner_without_auto_refresh_does_not_try_again)
{
    OpenScanner open(without_auto_refresh(), ScanStart::Failed);
    EXPECT_EQ(open.line(), "");
    open.run(120000);
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.line(), "4s active scan");
}

TEST(ble_scanner_says_why_it_cannot_start)
{
    EXPECT_EQ(OpenScanner(ScanOptions(), ScanStart::BluetoothOff).status(), "Bluetooth is off.");
    EXPECT_EQ(OpenScanner(ScanOptions(), ScanStart::Busy).status(), "Scanner unavailable.");
    EXPECT_EQ(OpenScanner(ScanOptions(), ScanStart::BluetoothOff).line(), "");
}

static void expect_an_early_end(ScanEnd how, const char *status)
{
    OpenScanner open;
    open.bluetooth.hear(1, "Lamp");
    open.bluetooth.end(how);
    open.run(500);
    EXPECT_EQ(open.status(), status);
    EXPECT_EQ(open.scanner->shown().count, 1u);
    EXPECT_EQ(open.line(), "Next scan in 30s");
}

TEST(ble_scanner_says_when_a_scan_is_interrupted_with_bluetooth_on)
{
    expect_an_early_end(ScanEnd::Interrupted, "Scan interrupted.");
}

TEST(ble_scanner_says_when_bluetooth_is_switched_off_during_a_scan)
{
    expect_an_early_end(ScanEnd::BluetoothOff, "Bluetooth is off.");
}

TEST(ble_scanner_works_while_the_clock_starts_again)
{
    OpenScanner open;
    fake_now() = UINT32_MAX - 33999;
    open.scanner->scan_now();
    open.bluetooth.hear(1, "Lamp");
    open.finish_scan();                                 /* the next scan is due at 0 */
    EXPECT_EQ(open.status(), "1 found, 1 named");
    open.run(29500);
    EXPECT_FALSE(open.scanner->is_scanning());
    EXPECT_EQ(open.scanner->shown().count, 1u);
    open.run(500);
    EXPECT_EQ(fake_now(), 0u);
    EXPECT_TRUE(open.scanner->is_scanning());
}

TEST(ble_scanner_in_a_build_without_bluetooth_only_talks)
{
    OpenScanner open(ScanOptions(), ScanStart::NotInThisBuild, false);
    EXPECT_FALSE(open.scanner->can_scan());
    EXPECT_EQ(open.status(), "Bluetooth scanning isn't in this build");
    open.run(60000);
    EXPECT_EQ(open.status(), "Bluetooth scanning isn't in this build");
    EXPECT_FALSE(open.scanner->is_list_due());
    open.scanner->scan_now();
    EXPECT_EQ(open.status(), "Demo scan ready.");
    open.scanner->clear();
    EXPECT_EQ(open.status(), "Demo list cleared.");
    open.change([](ScanOptions &options) { options.is_active = false; });
    EXPECT_TRUE(open.scanner->options().is_active);
    EXPECT_EQ(open.starts(), 0u);
}
#endif
