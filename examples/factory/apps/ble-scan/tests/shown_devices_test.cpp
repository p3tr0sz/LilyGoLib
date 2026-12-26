#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/domain/shown_devices.h"
#include "some_device.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace ble_scan;

/* The last address bytes, in the order shown. */
static std::string order_of(std::vector<FoundDevice> devices, Show show = Show::AllDevices)
{
    std::string order;
    const ShownDevices shown = shown_devices(devices.data(), devices.size(), show);
    for (size_t i = 0; i < shown.count; i++) order += std::to_string(shown.devices[i].id.address[5]) + " ";
    return order;
}

static std::string more_of(size_t count, Show show, size_t rows, size_t unnamed = 0)
{
    std::vector<FoundDevice> devices;
    for (size_t i = 0; i < count; i++) devices.push_back(some_device(static_cast<uint8_t>(i), i < unnamed ? "" : "Lamp"));
    MoreText text = "before";
    write_more(shown_devices(devices.data(), devices.size(), show), rows, text);
    return text;
}

TEST(ble_more_devices_than_rows_are_told_with_their_number)
{
    EXPECT_EQ(more_of(0, Show::AllDevices, 24), "");
    EXPECT_EQ(more_of(24, Show::AllDevices, 24), "");
    EXPECT_EQ(more_of(25, Show::AllDevices, 24), "Only 24 of 25 devices listed.");
    EXPECT_EQ(more_of(48, Show::AllDevices, 24, 30), "Only 24 of 48 devices listed.");
}

TEST(ble_more_devices_are_only_those_the_filter_lets_through)
{
    EXPECT_EQ(more_of(48, Show::NamedOnly, 24, 24), "");            /* 24 without a name, 24 with one */
    EXPECT_EQ(more_of(48, Show::NamedOnly, 24, 23), "Only 24 of 25 named devices listed.");
}

TEST(ble_shown_devices_can_be_none)
{
    const ShownDevices shown = shown_devices(nullptr, 0, Show::NamedOnly);
    EXPECT_EQ(shown.count, 0u);
    EXPECT_EQ(shown.all_count, 0u);
    EXPECT_TRUE(shown.find(some_device(1).id) == nullptr);
}

TEST(ble_shown_devices_start_with_our_own_and_then_the_strongest)
{
    EXPECT_EQ(order_of({ some_device(1, "", -70), some_device(2, "Lamp", -40), some_device(3, "T-Watch", -90),
                         some_device(4, "T-Deck", -80), some_device(5, "Ta", -30), some_device(6, "T", -35) }),
              "4 3 5 6 2 1 ");
}

TEST(ble_shown_devices_of_equal_strength_stand_by_time_and_then_by_address)
{
    EXPECT_EQ(order_of({ some_device(3, "", -50, 1000), some_device(2, "", -50, 1000), some_device(9, "", -50, 2000) }),
              "9 2 3 ");
    EXPECT_EQ(order_of({ some_device(1, "", -50, UINT32_MAX), some_device(2, "", -50, 5) }), "2 1 ");
}

TEST(ble_shown_devices_of_the_same_address_stand_by_its_type)
{
    FoundDevice random = some_device(1, "Random");
    random.id.address_type = 1;
    std::vector<FoundDevice> devices = { random, some_device(1, "Public") };
    EXPECT_STREQ(shown_devices(devices.data(), 2, Show::AllDevices).devices[0].name, "Public");
}

TEST(ble_shown_devices_leave_out_the_unnamed_ones_but_count_them)
{
    std::vector<FoundDevice> devices = { some_device(1, "", -30), some_device(2, "Lamp", -70), some_device(3, "", -40),
                                         some_device(4, "Fan", -60) };
    EXPECT_EQ(order_of(devices, Show::NamedOnly), "4 2 ");
    const ShownDevices shown = shown_devices(devices.data(), devices.size(), Show::NamedOnly);
    EXPECT_EQ(shown.count, 2u);
    EXPECT_EQ(shown.all_count, 4u);
    EXPECT_EQ(shown.named_count, 2u);
    EXPECT_TRUE(shown.find(some_device(1).id) == nullptr);
    EXPECT_STREQ(shown.find(some_device(2).id)->name, "Lamp");
}

TEST(ble_shown_devices_find_the_right_type_of_address)
{
    FoundDevice random = some_device(1, "Random", -30);
    random.id.address_type = 1;
    std::vector<FoundDevice> devices = { random, some_device(1, "Public") };
    const ShownDevices shown = shown_devices(devices.data(), devices.size(), Show::AllDevices);
    EXPECT_STREQ(shown.find(some_device(1).id)->name, "Public");
    EXPECT_STREQ(shown.find(random.id)->name, "Random");
}
#endif
