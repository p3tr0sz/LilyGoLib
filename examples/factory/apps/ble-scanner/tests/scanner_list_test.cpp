#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scanner_list_test.cpp
 * @brief The devices the scanner shows, which one is selected, and when the list is drawn again.
 */
#include "scanner_fixture.h"

#include "some_device.h"
#include "tools/host_test.h"

using namespace ble_scanner;

TEST(ble_list_is_drawn_every_2_seconds_while_scanning)
{
    OpenScanner open;
    open.run(2000);
    EXPECT_FALSE(open.scanner->is_list_due());
    open.run(500);
    EXPECT_TRUE(open.scanner->is_list_due());
    open.scanner->list_drawn();
    EXPECT_FALSE(open.scanner->is_list_due());
}

TEST(ble_list_is_drawn_at_once_when_a_scan_ends_and_then_every_3_seconds)
{
    OpenScanner open;
    open.finish_scan();
    EXPECT_TRUE(open.scanner->is_list_due());
    open.scanner->list_drawn();
    open.run(3000);
    EXPECT_FALSE(open.scanner->is_list_due());
    open.run(500);
    EXPECT_TRUE(open.scanner->is_list_due());
}

TEST(ble_list_forgets_a_device_45_seconds_after_it_was_heard)
{
    OpenScanner open(without_auto_refresh());
    open.bluetooth.hear(1, "Lamp");
    open.run(45000);
    EXPECT_EQ(open.scanner->shown().count, 1u);
    open.run(500);
    EXPECT_EQ(open.scanner->shown().count, 0u);
}

TEST(ble_list_takes_48_devices_and_no_more)
{
    OpenScanner open(all_devices());
    for (int i = 0; i < 60; i++) open.bluetooth.hear(static_cast<uint8_t>(i), "", static_cast<int8_t>(-100 + i));
    open.run(500);
    EXPECT_EQ(open.scanner->shown().count, 48u);
    EXPECT_EQ(open.scanner->shown().devices[0].rssi, -41);
    EXPECT_EQ(open.scanner->shown().devices[47].rssi, -88);
}

TEST(ble_list_is_empty_after_clear_and_a_scan_runs)
{
    OpenScanner open;
    open.bluetooth.hear(1, "Lamp");
    open.finish_scan();
    open.scanner->select(some_device(1).id);
    open.scanner->clear();
    EXPECT_EQ(open.scanner->shown().count, 0u);
    EXPECT_EQ(open.scanner->shown().all_count, 0u);
    EXPECT_TRUE(open.scanner->selected() == nullptr);
    EXPECT_TRUE(open.scanner->is_scanning());
    open.run(500);
    EXPECT_EQ(open.scanner->shown().count, 0u);
    open.finish_scan();
    EXPECT_EQ(open.status(), "Scan complete. No devices.");
    open.scanner->scan_now();
    open.bluetooth.hear(1, "Lamp");
    open.run(500);
    EXPECT_EQ(open.scanner->shown().count, 1u);
    EXPECT_TRUE(open.scanner->selected() == nullptr);       /* heard again, but not selected again */
}

TEST(ble_list_says_why_it_is_empty)
{
    OpenScanner open;
    EXPECT_STREQ(open.scanner->empty_list_text(), "Scanning for named devices...");
    open.finish_scan();
    EXPECT_STREQ(open.scanner->empty_list_text(), "No named BLE devices found.");
    open.scanner->scan_now();
    open.bluetooth.hear(1);
    open.run(500);
    EXPECT_STREQ(open.scanner->empty_list_text(), "Only unnamed devices hidden by filter.");

    OpenScanner all(all_devices());
    EXPECT_STREQ(all.scanner->empty_list_text(), "Scanning...");
    all.finish_scan();
    EXPECT_STREQ(all.scanner->empty_list_text(), "No BLE devices found.");

    OpenScanner no_bluetooth(ScanOptions(), ScanStart::NotInThisBuild, false);
    EXPECT_STREQ(no_bluetooth.scanner->empty_list_text(), "BLE scan is not available in this build.");
}

/* The order changes with every tick, so a device is selected by its address and not by its place. */
TEST(ble_list_keeps_the_selected_device_when_the_order_changes)
{
    OpenScanner open;
    open.bluetooth.hear(1, "Lamp", -40);
    open.bluetooth.hear(2, "Fan", -60);
    open.run(500);
    open.scanner->select(open.scanner->shown().devices[1].id);
    EXPECT_STREQ(open.scanner->selected()->name, "Fan");
    open.bluetooth.hear(2, "Fan", -30);
    open.run(500);
    EXPECT_STREQ(open.scanner->shown().devices[0].name, "Fan");
    EXPECT_STREQ(open.scanner->selected()->name, "Fan");
}

TEST(ble_list_has_no_selected_device_while_it_is_gone_but_finds_it_again)
{
    OpenScanner open(without_auto_refresh());
    open.bluetooth.hear(1, "Lamp");
    open.finish_scan();
    open.scanner->select(some_device(1).id);
    open.run(45000);
    EXPECT_TRUE(open.scanner->selected() == nullptr);
    open.scanner->scan_now();
    open.bluetooth.hear(1, "Lamp");
    open.run(500);
    EXPECT_STREQ(open.scanner->selected()->name, "Lamp");
}

TEST(ble_list_selects_the_first_device_and_stays_with_it)
{
    OpenScanner open;
    EXPECT_TRUE(open.scanner->selected_or_first() == nullptr);
    open.bluetooth.hear(1, "Lamp", -60);
    open.run(500);
    EXPECT_STREQ(open.scanner->selected_or_first()->name, "Lamp");
    open.bluetooth.hear(2, "Fan", -30);
    open.run(500);
    EXPECT_STREQ(open.scanner->selected_or_first()->name, "Lamp");
    open.change([](ScanOptions &options) { options.is_named_only = false; });
    EXPECT_STREQ(open.scanner->selected_or_first()->name, "Fan");       /* another filter lets go of it */
}
#endif
