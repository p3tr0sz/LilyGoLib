#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/domain/device_text.h"
#include "some_device.h"

#include "tools/host_test.h"

#include <string>

using namespace ble_scan;

static std::string kind_of(bool is_connectable, bool is_scannable, bool is_legacy)
{
    FoundDevice device;
    device.is_connectable = is_connectable;
    device.is_scannable = is_scannable;
    device.is_legacy = is_legacy;
    KindText text;
    write_kind(device, text);
    return text;
}

TEST(ble_text_names_every_kind_of_device)
{
    EXPECT_EQ(kind_of(true, true, true), "Conn Scan Legacy");
    EXPECT_EQ(kind_of(true, false, true), "Conn Legacy");
    EXPECT_EQ(kind_of(false, true, false), "Scan Ext");
    EXPECT_EQ(kind_of(false, false, false), "Beacon Ext");
}

TEST(ble_text_counts_seconds_since_a_device_was_heard)
{
    EXPECT_EQ(seconds_since_heard(some_device(1, "", -50, 1000), 3999), 2u);
    EXPECT_EQ(seconds_since_heard(some_device(1, "", -50, 1000), 1000), 0u);
    EXPECT_EQ(seconds_since_heard(some_device(1, "", -50, 1000), 990), 0u);
    EXPECT_EQ(seconds_since_heard(some_device(1, "", -50, UINT32_MAX - 499), 1500), 2u);
}

TEST(ble_text_of_a_row_on_the_watch)
{
    FoundDevice device = some_device(0x7e, "Mi Band 7", -63, 1000);
    device.is_connectable = true;
    RowTexts row = watch_row(device, 4000);
    EXPECT_STREQ(row.title, "Mi Band 7");
    EXPECT_STREQ(row.detail, "Conn Legacy \xC2\xB7 3s ago");
    EXPECT_STREQ(row.signal, "-63 dBm");
    device.set_name("", Letters::Latin);
    EXPECT_EQ(std::string(watch_row(device, 4000).title), "c8:2b:96:11:04:7e");
}

TEST(ble_text_of_a_row_on_the_other_boards)
{
    FoundDevice device = some_device(0x7e, "Mi Band 7", -128, 1000);
    device.is_connectable = device.is_scannable = true;
    RowTexts row = board_row(device, 46000);
    EXPECT_STREQ(row.title, "Mi Band 7");
    EXPECT_STREQ(row.detail, "c8:2b:96:11:04:7e  Conn Scan Legacy  45s");
    EXPECT_STREQ(row.signal, "-128 dBm");
    device.set_name("", Letters::Latin);
    EXPECT_EQ(std::string(board_row(device, 46000).title), "<unnamed>");
}

TEST(ble_text_of_a_row_holds_the_longest_name_and_time)
{
    const std::string name(LONGEST_NAME, 'n');
    FoundDevice device = some_device(1, name.c_str(), -50, 0);
    device.is_connectable = device.is_scannable = true;
    const RowTexts row = board_row(device, INT32_MAX);
    EXPECT_EQ(std::string(row.title), name);
    EXPECT_STREQ(row.detail, "c8:2b:96:11:04:01  Conn Scan Legacy  2147483s");
}
#endif
