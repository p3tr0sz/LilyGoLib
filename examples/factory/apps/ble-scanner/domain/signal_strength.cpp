#include "signal_strength.h"

namespace ble_scanner {

SignalStrength strength_of(int8_t rssi)
{
    if (rssi >= -55) return SignalStrength::Strong;
    if (rssi >= -72) return SignalStrength::Good;
    if (rssi >= -85) return SignalStrength::Weak;
    return SignalStrength::VeryWeak;
}

int32_t percent_of(int8_t rssi)
{
    if (rssi >= -35) return 100;
    if (rssi <= -95) return 0;
    return (rssi + 95) * 100 / 60;
}

}   // namespace ble_scanner
