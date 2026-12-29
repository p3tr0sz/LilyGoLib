#include "power_words.h"

namespace power {

bool offers_sleep(PowerOffKind kind)
{
    return kind != PowerOffKind::DeepSleep;
}

const char *power_off_hint(PowerOffKind kind)
{
    return kind == PowerOffKind::DeepSleep ? "Hold to power off, BOOT wakes" : "Hold to power off";
}

const char *power_off_row(PowerOffKind kind)
{
    return kind == PowerOffKind::ShipMode ? "Ship mode" : "Power off";
}

const char *ship_mode_line(bool can_shut_down)
{
    return can_shut_down ? "Ready: hold Ship mode" : "Unplug USB-C to use ship mode";
}

Explanation explanation(PowerOffKind kind)
{
    switch (kind) {
    case PowerOffKind::Shutdown:
        break;
    case PowerOffKind::ShipMode:
        return { "BATTERY ISOLATION", "Ship Mode",
                 "Ship mode disconnects the battery path. Unplug USB-C first; hold Power or reconnect USB-C to wake." };
    case PowerOffKind::DeepSleep:
        return { "LOW-POWER STANDBY", "Deep Sleep",
                 "This device has no PMIC. Power off is simulated with deep sleep; press BOOT to wake." };
    }
    return { "HARDWARE SHUTDOWN", "Power Off",
             "The PMIC cuts system power completely. Hold Power or connect USB-C to start again." };
}

const char *power_off_detail(PowerOffKind kind, bool can_shut_down)
{
    switch (kind) {
    case PowerOffKind::Shutdown:
        break;
    case PowerOffKind::ShipMode:
        return can_shut_down ? "Disconnect battery path" : "Disconnect USB-C to continue";
    case PowerOffKind::DeepSleep:
        return "Simulate power off until BOOT";
    }
    return "Cut system power completely";
}

const char *sleep_detail(PowerOffKind kind)
{
    return kind == PowerOffKind::Shutdown ? "Deep sleep until Power button" : "Deep sleep until BOOT";
}

}   // namespace power
