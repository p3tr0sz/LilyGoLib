/**
 * @file  battery_hal.cpp
 * @brief Reads the battery on every board, and in the simulator.
 */
#include "../power.h"

#include "hal_interface.h"

BatteryReading read_battery()
{
    power_monitor_snapshot_t power;
    hw_get_power_monitor_snapshot(power);
    const bool is_known = power.battery_mv.valid && power.battery_mv.value > 0 && power.battery_mv.value < UINT16_MAX &&
                          power.vbus_present_valid && !(power.battery_present_valid && !power.battery_present);
    /* The pager can give power out at its USB port; the voltage there is its own then. */
    const bool has_usb = power.vbus_present && !power.otg_enabled;
    return { is_known ? static_cast<uint16_t>(power.battery_mv.value) : uint16_t(0), has_usb };
}
