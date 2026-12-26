#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scanner/domain/device_list.h"
#include "some_device.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace ble_scanner;

namespace {

struct Heard {
    std::vector<FoundDevice> places = std::vector<FoundDevice>(DeviceList::MOST);   /* one more is an overflow */
    DeviceList list{ places.data() };

    void fill(int8_t rssi, uint32_t heard_ms)
    {
        for (size_t i = 0; i < DeviceList::MOST; i++) list.hear(some_device(static_cast<uint8_t>(i), "", rssi, heard_ms));
    }

    bool has(uint8_t last_address_byte) const
    {
        for (const FoundDevice &device : list) {
            if (device.id == some_device(last_address_byte).id) return true;
        }
        return false;
    }
};

constexpr uint8_t NEW_ONE = 200;

}   // namespace

TEST(ble_list_starts_empty_and_can_be_cleared)
{
    Heard heard;
    EXPECT_EQ(heard.list.count(), 0u);
    heard.list.forget_old(5);
    heard.list.hear(some_device(1));
    EXPECT_EQ(heard.list.count(), 1u);
    heard.list.clear();
    EXPECT_EQ(heard.list.count(), 0u);
    heard.list.hear(some_device(1));
    EXPECT_EQ(heard.list.begin()->times_heard, 1u);
}

TEST(ble_list_has_a_device_once)
{
    Heard heard;
    heard.list.hear(some_device(1, "", -50, 1000));
    heard.list.hear(some_device(1, "Lamp", -60, 2000));
    EXPECT_EQ(heard.list.count(), 1u);
    EXPECT_STREQ(heard.list.begin()->name, "Lamp");
    EXPECT_EQ(heard.list.begin()->times_heard, 2u);
}

TEST(ble_list_keeps_the_same_address_of_another_type_apart)
{
    Heard heard;
    FoundDevice random = some_device(1);
    random.id.address_type = 1;
    heard.list.hear(some_device(1));
    heard.list.hear(random);
    EXPECT_EQ(heard.list.count(), 2u);
}

TEST(ble_list_forgets_a_device_after_45_seconds)
{
    Heard heard;
    heard.list.hear(some_device(1, "", -50, 1000));
    heard.list.forget_old(46000);
    EXPECT_EQ(heard.list.count(), 1u);
    heard.list.forget_old(46001);
    EXPECT_EQ(heard.list.count(), 0u);
}

TEST(ble_list_forgets_old_devices_when_it_hears_a_new_one)
{
    Heard heard;
    heard.list.hear(some_device(1, "", -50, 1000));
    heard.list.hear(some_device(2, "", -50, 46001));
    EXPECT_EQ(heard.list.count(), 1u);
    EXPECT_TRUE(heard.has(2));
}

TEST(ble_list_keeps_a_device_heard_after_the_clock_was_read)
{
    Heard heard;
    heard.list.hear(some_device(1, "", -50, 1003));
    heard.list.forget_old(1000);
    EXPECT_EQ(heard.list.count(), 1u);
}

TEST(ble_list_works_while_the_clock_starts_again)
{
    Heard heard;
    heard.list.hear(some_device(1, "", -50, UINT32_MAX - 999));
    heard.list.hear(some_device(2, "", -50, 500));
    heard.list.forget_old(44000);
    EXPECT_EQ(heard.list.count(), 2u);
    heard.list.forget_old(44001);
    EXPECT_FALSE(heard.has(1));
    EXPECT_TRUE(heard.has(2));
}

TEST(ble_list_that_is_full_drops_the_one_heard_longest_ago)
{
    Heard heard;
    heard.fill(-50, 2000);
    heard.list.hear(some_device(7, "", -30, 3000));
    heard.list.hear(some_device(8, "", -30, UINT32_MAX));       /* long before the others */
    EXPECT_EQ(heard.list.count(), DeviceList::MOST);
    heard.list.hear(some_device(NEW_ONE, "", -90, 3000));
    EXPECT_EQ(heard.list.count(), DeviceList::MOST);
    EXPECT_TRUE(heard.has(NEW_ONE));
    EXPECT_TRUE(heard.has(7));
    EXPECT_FALSE(heard.has(8));
}

TEST(ble_list_that_is_full_drops_the_weakest_of_equally_old_ones)
{
    Heard heard;
    heard.fill(-50, 1000);
    heard.list.hear(some_device(9, "", -80, 1000));
    heard.list.hear(some_device(NEW_ONE, "", -60, 1000));
    EXPECT_FALSE(heard.has(9));
    EXPECT_TRUE(heard.has(NEW_ONE));
}

TEST(ble_list_that_is_full_does_not_take_an_equally_old_weaker_device)
{
    Heard heard;
    heard.fill(-50, 1000);
    heard.list.hear(some_device(NEW_ONE, "", -90, 1000));
    EXPECT_EQ(heard.list.count(), DeviceList::MOST);
    EXPECT_FALSE(heard.has(NEW_ONE));
}

TEST(ble_list_that_is_full_still_updates_its_devices)
{
    Heard heard;
    heard.fill(-50, 1000);
    heard.list.hear(some_device(3, "Lamp", -90, 1000));
    EXPECT_EQ(heard.list.count(), DeviceList::MOST);
    EXPECT_STREQ((heard.list.begin() + 3)->name, "Lamp");
}
#endif
