#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scanner_options_test.cpp
 * @brief What a change of an option does, during a scan and between two.
 */
#include "scanner_fixture.h"

#include "tools/host_test.h"

using namespace ble_scan;

static void turn_active_off(ScanOptions &options) { options.is_active = false; }
static void turn_auto_refresh_off(ScanOptions &options) { options.is_auto_refresh = false; }
static void turn_auto_refresh_on(ScanOptions &options) { options.is_auto_refresh = true; }
static void show_all(ScanOptions &options) { options.is_named_only = false; }
static void show_named(ScanOptions &options) { options.is_named_only = true; }
static void scan_every_minute(ScanOptions &options) { options.every = ScanEvery::Seconds60; }

TEST(ble_options_are_kept_with_every_change)
{
    OpenScanner open;
    open.change(turn_active_off);
    EXPECT_FALSE(open.store.options.is_active);
    open.change(show_all);
    EXPECT_FALSE(open.store.options.is_named_only);
    open.change(turn_auto_refresh_off);
    EXPECT_FALSE(open.store.options.is_auto_refresh);
    open.change(scan_every_minute);
    EXPECT_TRUE(open.store.options.every == ScanEvery::Seconds60);
}

/* One tapped switch would replace all the others with the defaults. */
TEST(ble_options_that_could_not_be_read_are_not_saved_over)
{
    OpenScanner open;
    scan_every_minute(open.store.options);
    open.store.is_readable = false;
    open.scanner = std::make_unique<Scanner>(open.parts());
    open.scanner->open();
    EXPECT_TRUE(open.scanner->options() == ScanOptions());
    open.change(turn_active_off);
    EXPECT_FALSE(open.scanner->options().is_active);
    EXPECT_TRUE(open.store.options.is_active);
    EXPECT_TRUE(open.store.options.every == ScanEvery::Seconds60);
}

TEST(ble_options_that_stay_the_same_change_nothing)
{
    OpenScanner open;
    open.change([](ScanOptions &) {});
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.status(), "Scanning...");
}

TEST(ble_options_another_mode_starts_a_running_scan_again)
{
    OpenScanner open;
    open.change(turn_active_off);
    EXPECT_EQ(open.starts(), 2u);
    EXPECT_TRUE(open.bluetooth.settings.mode == ScanMode::Passive);
    EXPECT_EQ(open.status(), "Scanning...");
}

TEST(ble_options_another_mode_between_scans_scans_in_a_second)
{
    OpenScanner open;
    open.finish_scan();
    open.change(turn_active_off);
    EXPECT_EQ(open.status(), "Scan settings updated.");
    open.run(500);
    EXPECT_EQ(open.starts(), 1u);
    open.run(500);
    EXPECT_EQ(open.starts(), 2u);
}

TEST(ble_options_another_mode_without_auto_refresh_waits_for_the_person)
{
    OpenScanner open(without_auto_refresh());
    open.finish_scan();
    open.change(turn_active_off);
    EXPECT_EQ(open.status(), "Scan settings updated.");
    open.run(60000);
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.line(), "4s passive scan");
}

TEST(ble_options_auto_refresh_off_lets_a_scan_end)
{
    OpenScanner open;
    open.change(turn_auto_refresh_off);
    EXPECT_EQ(open.status(), "Auto refresh off.");
    EXPECT_TRUE(open.scanner->is_scanning());
    open.finish_scan();
    open.run(120000);
    EXPECT_EQ(open.starts(), 1u);
}

TEST(ble_options_auto_refresh_off_between_scans_cancels_the_next)
{
    OpenScanner open;
    open.finish_scan();
    open.change(turn_auto_refresh_off);
    EXPECT_EQ(open.status(), "Ready.");
    open.run(120000);
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.line(), "4s active scan");
}

TEST(ble_options_auto_refresh_on_scans_in_a_second)
{
    OpenScanner open(without_auto_refresh());
    open.finish_scan();
    open.change(turn_auto_refresh_on);
    EXPECT_EQ(open.status(), "Auto refresh on.");
    open.run(1000);
    EXPECT_EQ(open.starts(), 2u);
    open.change(turn_auto_refresh_off);
    open.change(turn_auto_refresh_on);
    EXPECT_EQ(open.starts(), 2u);                   /* one is running */
}

TEST(ble_options_another_interval_scans_in_a_second_and_then_counts)
{
    OpenScanner open;
    open.finish_scan();
    open.change(scan_every_minute);
    EXPECT_EQ(open.status(), "Scan interval updated.");
    open.run(1000);
    EXPECT_EQ(open.line(), "4s active scan / 60s period");
    open.finish_scan();
    EXPECT_EQ(open.line(), "Next scan in 60s");
}

TEST(ble_options_another_interval_during_a_scan_counts_after_it)
{
    OpenScanner open;
    open.change(scan_every_minute);
    EXPECT_EQ(open.starts(), 1u);
    EXPECT_EQ(open.line(), "4s active scan / 30s period");
    open.finish_scan();
    EXPECT_EQ(open.line(), "Next scan in 60s");
}

TEST(ble_options_another_filter_shows_at_once_what_was_heard)
{
    OpenScanner open;
    open.bluetooth.hear(1);
    open.bluetooth.hear(2, "Lamp");
    open.change(show_all);
    EXPECT_EQ(open.status(), "Showing all devices.");
    EXPECT_EQ(open.scanner->shown().count, 2u);
    EXPECT_TRUE(open.scanner->is_list_due());
    open.change(show_named);
    EXPECT_EQ(open.status(), "Showing named devices only.");
    EXPECT_EQ(open.scanner->shown().count, 1u);
    EXPECT_EQ(open.starts(), 1u);
}
#endif
