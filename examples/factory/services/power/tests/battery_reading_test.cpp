#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  battery_reading_test.cpp
 * @brief Host tests for what is believed of the answers of a power chip.
 */
#include "tools/host_test.h"

#include "services/power/battery_reading.h"

#include <initializer_list>

namespace {

/* 3200 mV, no USB, and the chip answers to everything. */
PowerChipAnswer on_battery()
{
    PowerChipAnswer answer = {};
    answer.battery_mv = 3200;
    answer.knows_usb = true;
    return answer;
}

void expect_reading(const PowerChipAnswer &answer, uint16_t millivolts, bool has_usb)
{
    const BatteryReading reading = battery_reading_of(answer);
    EXPECT_EQ(reading.millivolts, millivolts);
    EXPECT_EQ(reading.has_usb, has_usb);
}

}   // namespace

TEST(battery_reading_is_what_the_chip_measures)
{
    PowerChipAnswer answer = on_battery();
    expect_reading(answer, 3200, false);
    answer.has_voltage_at_usb = true;
    expect_reading(answer, 3200, true);
}

TEST(battery_reading_has_no_voltage_without_a_battery_whatever_is_measured)
{
    PowerChipAnswer answer = on_battery();
    answer.is_battery_missing = true;
    expect_reading(answer, 0, false);
    answer.has_voltage_at_usb = true;
    expect_reading(answer, 0, true);
}

TEST(battery_reading_does_not_take_its_own_power_at_the_port_for_usb)
{
    PowerChipAnswer answer = on_battery();
    answer.has_voltage_at_usb = answer.gives_power_out = true;
    expect_reading(answer, 3200, false);
}

/* Or a watch that charges would be switched off. */
TEST(battery_reading_is_not_known_when_the_chip_does_not_say_whether_usb_is_there)
{
    PowerChipAnswer answer = on_battery();
    answer.knows_usb = false;
    expect_reading(answer, 0, false);
}

TEST(battery_reading_is_not_known_when_the_voltage_is_none)
{
    for (const uint32_t millivolts : { 0u, 65535u, 65536u + 3200u, UINT32_MAX }) {
        PowerChipAnswer answer = on_battery();
        answer.battery_mv = millivolts;
        expect_reading(answer, 0, false);
    }
}
#endif /* LIFECYCLE_HOST_TEST */
