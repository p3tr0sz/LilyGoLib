#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scanner/domain/device_details.h"
#include "some_device.h"

#include "tools/host_test.h"

#include <cstdio>
#include <string>

using namespace ble_scanner;

static std::string detail(const FoundDevice &device, Detail which)
{
    return details_of(&device, 4000)[which];
}

static std::string address_line(uint8_t type)
{
    FoundDevice device = some_device(0x7e);
    device.id.address_type = type;
    return detail(device, Detail::Address);
}

static std::string maker_line(std::string_view data)
{
    FoundDevice device;
    device.set_maker_data(data);
    return detail(device, Detail::MakerData);
}

static std::string service_line(uint8_t count)
{
    FoundDevice device;
    device.service_count = count;
    snprintf(device.first_service, sizeof(device.first_service), "6e400001-b5a3-f393-e0a9-e50e24dcca9e");
    return detail(device, Detail::Service);
}

TEST(ble_details_of_no_device_are_dashes)
{
    const DeviceDetails details = details_of(nullptr, 4000);
    for (const DeviceDetails::Text &text : details.texts) EXPECT_STREQ(text, "--");
}

TEST(ble_details_of_a_device_that_says_nothing)
{
    const FoundDevice device = some_device(0x7e, "", -50, 1000);
    EXPECT_EQ(detail(device, Detail::Name), "<unnamed>");
    EXPECT_EQ(detail(device, Detail::Address), "c8:2b:96:11:04:7e  Public");
    EXPECT_EQ(detail(device, Detail::Signal), "-50 dBm");
    EXPECT_EQ(detail(device, Detail::Type), "Beacon Legacy");
    EXPECT_EQ(detail(device, Detail::Seen), "1 adv  3s ago");
    EXPECT_EQ(detail(device, Detail::Service), "--");
    EXPECT_EQ(detail(device, Detail::MakerData), "--");
    EXPECT_EQ(detail(device, Detail::Advertisement), "0 bytes");
}

TEST(ble_details_of_a_device_that_says_a_lot)
{
    FoundDevice device = some_device(1, "Lamp", -50, 1000);
    device.has_tx_power = true;
    device.tx_power = -127;
    device.has_appearance = true;
    device.appearance = 0x03C1;
    device.advertised_bytes = 31;
    EXPECT_EQ(detail(device, Detail::Name), "Lamp");
    EXPECT_EQ(detail(device, Detail::Signal), "-50 dBm  TX -127");
    EXPECT_EQ(detail(device, Detail::Advertisement), "31 bytes  appearance 0x03C1");
}

TEST(ble_details_name_every_type_of_address)
{
    EXPECT_EQ(address_line(1), "c8:2b:96:11:04:7e  Random");
    EXPECT_EQ(address_line(2), "c8:2b:96:11:04:7e  RPA Public");
    EXPECT_EQ(address_line(3), "c8:2b:96:11:04:7e  RPA Random");
    EXPECT_EQ(address_line(4), "c8:2b:96:11:04:7e  Unknown");
    EXPECT_EQ(address_line(255), "c8:2b:96:11:04:7e  Unknown");
}

TEST(ble_details_show_the_maker_and_ten_bytes)
{
    EXPECT_EQ(maker_line("\x4C"), "Raw  4C");
    EXPECT_EQ(maker_line(std::string_view("\x4C\0", 2)), "0x004C  4C 00");
    EXPECT_EQ(maker_line("0123456789"), "0x3130  30 31 32 33 34 35 36 37 38 39");
    EXPECT_EQ(maker_line("0123456789A"), "0x3130  30 31 32 33 34 35 36 37 38 39 ...");
}

TEST(ble_details_show_the_first_service_and_how_many_more)
{
    EXPECT_EQ(service_line(0), "--");
    EXPECT_EQ(service_line(1), "6e400001-b5a3-f393-e0a9-e50e24dcca9e");
    EXPECT_EQ(service_line(2), "6e400001-b5a3-f393-e0a9-e50e24dcca9e +1");
    EXPECT_EQ(service_line(255), "6e400001-b5a3-f393-e0a9-e50e24dcca9e +254");
}

TEST(ble_details_hold_the_longest_name_and_count)
{
    const std::string name(FoundDevice::LONGEST_NAME, 'n');
    FoundDevice device = some_device(1, name.c_str(), -50, 1000);
    device.times_heard = UINT32_MAX;
    EXPECT_EQ(detail(device, Detail::Name), name);
    EXPECT_EQ(detail(device, Detail::Seen), "4294967295 adv  3s ago");
}
#endif
