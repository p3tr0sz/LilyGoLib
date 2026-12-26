#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/application/heard_device.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace ble_scan;

static BluetoothReport report_with(const std::vector<uint8_t> &data, BluetoothReport::Kind kind)
{
    BluetoothReport report;
    report.kind = kind;
    report.address = { 1, 2, 3, 4, 5, 6 };
    report.address_type = 1;
    report.rssi = -61;
    report.is_scannable = true;
    report.is_legacy = false;
    report.advertised_bytes = 21;
    report.data = data.data();
    report.length = data.size();
    return report;
}

/* Name "Lamp", 4 dBm, appearance 0x03C1, two services, a maker with one more byte. */
static const std::vector<uint8_t> EVERYTHING = { 5, 0x09, 'L', 'a', 'm', 'p', 2, 0x0A, 4, 3, 0x19, 0xC1, 0x03,
                                                 5, 0x03, 0xE0, 0xFE, 0x0F, 0x18, 4, 0xFF, 0x4C, 0x00, 0x12 };

TEST(ble_heard_device_has_everything_of_a_complete_report)
{
    const FoundDevice device = heard_device(report_with(EVERYTHING, BluetoothReport::Kind::Complete), 77, Letters::Latin);
    EXPECT_EQ(device.id.address[5], 6);
    EXPECT_EQ(device.id.address_type, 1);
    EXPECT_EQ(device.rssi, -61);
    EXPECT_FALSE(device.is_connectable);
    EXPECT_TRUE(device.is_scannable);
    EXPECT_FALSE(device.is_legacy);
    EXPECT_EQ(device.advertised_bytes, 21);
    EXPECT_EQ(device.last_heard_ms, 77u);
    EXPECT_STREQ(device.name, "Lamp");
    EXPECT_TRUE(device.has_tx_power);
    EXPECT_EQ(device.tx_power, 4);
    EXPECT_TRUE(device.has_appearance);
    EXPECT_EQ(device.appearance, 0x03C1);
    EXPECT_EQ(device.service_count, 2);
    EXPECT_STREQ(device.first_service, "0xfee0");
    EXPECT_EQ(device.maker_data_size, 3);
    EXPECT_EQ(device.maker_data[2], 0x12);
    EXPECT_EQ(device.scans_heard_in, 0u);
}

TEST(ble_heard_device_counts_with_the_first_report_and_waits_for_the_rest)
{
    const FoundDevice device = heard_device(report_with(EVERYTHING, BluetoothReport::Kind::First), 77, Letters::Latin);
    EXPECT_EQ(device.scans_heard_in, 1u);
    EXPECT_STREQ(device.name, "Lamp");
    EXPECT_TRUE(device.has_tx_power);
    EXPECT_EQ(device.service_count, 0);
    EXPECT_EQ(device.maker_data_size, 0);
    EXPECT_FALSE(device.has_appearance);
}

TEST(ble_heard_device_with_a_name_cut_off_in_a_letter_has_the_whole_letters)
{
    const std::vector<uint8_t> data = { 5, 0x08, 'K', 0xC3, 0xBC, 0xC3 };       /* the short name */
    const BluetoothReport report = report_with(data, BluetoothReport::Kind::Complete);
    EXPECT_EQ(std::string(heard_device(report, 0, Letters::Latin).name), "K\xC3\xBC");
    EXPECT_EQ(std::string(heard_device(report, 0, Letters::Ascii).name), "Ku");
}

TEST(ble_heard_device_can_say_nothing)
{
    BluetoothReport report;
    const FoundDevice device = heard_device(report, 0, Letters::Latin);
    EXPECT_FALSE(device.has_name());
    EXPECT_FALSE(device.has_tx_power);
    EXPECT_EQ(device.service_count, 0);
    EXPECT_STREQ(device.first_service, "");
}

TEST(ble_heard_device_survives_data_that_is_cut_off)
{
    for (size_t length = 0; length < EVERYTHING.size(); length++) {
        const std::vector<uint8_t> part(EVERYTHING.begin(), EVERYTHING.begin() + static_cast<long>(length));
        const FoundDevice device = heard_device(report_with(part, BluetoothReport::Kind::Complete), 0, Letters::Latin);
        EXPECT_EQ(std::string(device.name), length < 6 ? "" : "Lamp");
        EXPECT_EQ(device.has_tx_power, length >= 9);
        EXPECT_EQ(device.maker_data_size, 0);
    }
}

TEST(ble_heard_device_survives_a_very_long_name_and_many_services)
{
    std::vector<uint8_t> data = { 255, 0x09 };
    data.insert(data.end(), 254, 'n');
    EXPECT_EQ(std::string(heard_device(report_with(data, BluetoothReport::Kind::Complete), 0, Letters::Latin).name),
              std::string(63, 'n'));

    std::vector<uint8_t> services;
    for (int field = 0; field < 3; field++) {
        services.insert(services.end(), { 255, 0x03 });
        services.insert(services.end(), 254, 0x18);
    }
    EXPECT_EQ(heard_device(report_with(services, BluetoothReport::Kind::Complete), 0, Letters::Latin).service_count, 255);
}
#endif
