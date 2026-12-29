/**
 * @file  power_switch_hal.cpp
 * @brief The PowerSwitch of every board, and of the simulator.
 */
#include "../power.h"

#include "../watch_end.h"
#include "hal_interface.h"

namespace {

class BoardPowerSwitch final : public PowerSwitch {
public:
    PowerOffKind kind() const override
    {
        switch (hw_get_power_off_mode()) {
        case HW_POWER_OFF_SHIP_MODE: return PowerOffKind::ShipMode;
        case HW_POWER_OFF_DEEP_SLEEP: return PowerOffKind::DeepSleep;
        case HW_POWER_OFF_SHUTDOWN: break;
        }
        return PowerOffKind::Shutdown;
    }
    const char *chip_name() const override { return hw_get_power_controller_name(); }
    bool has_usb() const override { return hw_adapter_is_connected(); }
    bool can_shut_down() const override { return hw_can_shutdown(); }
    bool shut_down() override { return hw_shutdown(); }
    void sleep() override { put_board_to_sleep(); }
    void restart() override { restart_board(); }
};

}   // namespace

PowerSwitch &power_switch()
{
    static BoardPowerSwitch board;
    return board;
}
