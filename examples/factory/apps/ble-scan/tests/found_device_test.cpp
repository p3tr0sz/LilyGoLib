#if defined(LIFECYCLE_HOST_TEST)
#include "some_device.h"

#include "tools/host_test.h"

#include <string>

using namespace ble_scan;

TEST(ble_device_takes_the_name_in_the_letters_of_the_board)
{
    FoundDevice device = some_device(1, "before");
    device.set_name("Caf\xC3\xA9", Letters::Latin);
    EXPECT_STREQ(device.name, "Caf\xC3\xA9");
    device.set_name("Caf\xC3\xA9", Letters::Ascii);
    EXPECT_STREQ(device.name, "Cafe");
    device.set_name("--- ...", Letters::Latin);
    EXPECT_FALSE(device.has_name());
}

TEST(ble_device_keeps_the_start_of_the_maker_data_and_its_whole_size)
{
    FoundDevice device;
    device.set_maker_data("\x4C\x01");
    EXPECT_EQ(device.maker_data_size, 2);
    EXPECT_EQ(device.maker_data[1], 1);
    device.set_maker_data("0123456789AB");
    EXPECT_EQ(device.maker_data_size, 12);
    EXPECT_EQ(device.maker_data[9], '9');
    device.set_maker_data(std::string(300, 'x'));
    EXPECT_EQ(device.maker_data_size, 255);
    device.set_maker_data("");
    EXPECT_EQ(device.maker_data_size, 0);
}

/* A device that has said everything. */
static FoundDevice talkative_device()
{
    FoundDevice device = some_device(1, "Lamp", -70, 1000);
    device.has_tx_power = true;
    device.tx_power = 4;
    device.is_connectable = device.is_scannable = true;
    device.set_maker_data("ab");
    device.service_count = 2;
    device.first_service[0] = 's';
    device.has_appearance = true;
    device.appearance = 961;
    device.advertised_bytes = 31;
    return device;
}

TEST(ble_device_keeps_what_a_newer_report_does_not_say)
{
    FoundDevice device = talkative_device();
    device.update(some_device(1, "", -40, 2000));
    EXPECT_STREQ(device.name, "Lamp");
    EXPECT_TRUE(device.has_tx_power);
    EXPECT_EQ(device.tx_power, 4);
    EXPECT_TRUE(device.is_connectable);
    EXPECT_TRUE(device.is_scannable);
    EXPECT_EQ(device.maker_data_size, 2);
    EXPECT_EQ(device.maker_data[0], 'a');
    EXPECT_EQ(device.service_count, 2);
    EXPECT_STREQ(device.first_service, "s");
    EXPECT_TRUE(device.has_appearance);
    EXPECT_EQ(device.appearance, 961);
    EXPECT_EQ(device.advertised_bytes, 31);
}

TEST(ble_device_takes_everything_a_newer_report_says)
{
    FoundDevice device = some_device(1, "Old", -40, 1000);
    FoundDevice report = talkative_device();
    report.is_legacy = false;
    report.last_heard_ms = 2000;
    device.update(report);
    EXPECT_STREQ(device.name, "Lamp");
    EXPECT_EQ(device.rssi, -70);
    EXPECT_EQ(device.tx_power, 4);
    EXPECT_EQ(device.maker_data_size, 2);
    EXPECT_EQ(device.service_count, 2);
    EXPECT_EQ(device.appearance, 961);
    EXPECT_EQ(device.advertised_bytes, 31);
    EXPECT_FALSE(device.is_legacy);
    EXPECT_EQ(device.last_heard_ms, 2000u);
}

TEST(ble_device_adds_up_how_often_it_was_heard)
{
    FoundDevice device = some_device(1);
    device.update(some_device(1));
    FoundDevice same_again = some_device(1);
    same_again.scans_heard_in = 0;
    device.update(same_again);
    EXPECT_EQ(device.scans_heard_in, 2u);
}
#endif
