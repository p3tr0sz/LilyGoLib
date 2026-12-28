#include "battery_reading.h"

BatteryReading battery_reading_of(const PowerChipAnswer &answer)
{
    const bool is_known = answer.knows_usb && !answer.is_battery_missing && answer.battery_mv < UINT16_MAX;
    const bool has_usb = answer.knows_usb && answer.has_voltage_at_usb && !answer.gives_power_out;
    return { is_known ? static_cast<uint16_t>(answer.battery_mv) : uint16_t(0), has_usb };
}
