#include "device_list.h"

#include <algorithm>

namespace ble_scanner {

/* Heard longer ago, or at the same time and weaker. */
static bool goes_before(const FoundDevice &a, const FoundDevice &b)
{
    const int32_t later_ms = static_cast<int32_t>(a.last_heard_ms - b.last_heard_ms);
    return later_ms != 0 ? later_ms < 0 : a.rssi < b.rssi;
}

void DeviceList::hear(const FoundDevice &report)
{
    forget_old(report.last_heard_ms);
    FoundDevice *const last = places_ + count_;
    FoundDevice *const known = std::find_if(places_, last, [&](const FoundDevice &d) { return d.id == report.id; });
    if (known != last) {
        known->update(report);
    } else if (count_ < MOST) {
        places_[count_++] = report;
    } else {
        FoundDevice *const first_to_go = std::min_element(places_, last, goes_before);
        if (!goes_before(report, *first_to_go)) *first_to_go = report;
    }
}

void DeviceList::forget_old(uint32_t now_ms)
{
    FoundDevice *const last = std::remove_if(places_, places_ + count_, [now_ms](const FoundDevice &device) {
        return static_cast<int32_t>(now_ms - device.last_heard_ms) > KEPT_MS;
    });
    count_ = static_cast<size_t>(last - places_);
}

}   // namespace ble_scanner
