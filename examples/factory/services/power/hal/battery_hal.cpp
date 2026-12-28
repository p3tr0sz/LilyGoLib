/**
 * @file  battery_hal.cpp
 * @brief Reads the battery on every board, and in the simulator.
 */
#include "../battery_reading.h"

#include "hal_interface.h"

BatteryReading read_battery()
{
    power_monitor_snapshot_t power;
    hw_get_power_monitor_snapshot(power);
    PowerChipAnswer answer = {};
    answer.battery_mv = power.battery_mv.valid && power.battery_mv.value > 0 ? static_cast<uint32_t>(power.battery_mv.value) : 0;
    answer.is_battery_missing = power.battery_present_valid && !power.battery_present;
    answer.knows_usb = power.vbus_present_valid;
    answer.has_voltage_at_usb = power.vbus_present;
    answer.gives_power_out = power.otg_enabled;
    return battery_reading_of(answer);
}
