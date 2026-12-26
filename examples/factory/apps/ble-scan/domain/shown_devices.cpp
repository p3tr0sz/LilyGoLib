#include "shown_devices.h"

#include <algorithm>
#include <cstdio>

namespace ble_scan {

static bool is_ours(const FoundDevice &device)
{
    return device.name[0] == 'T' && device.name[1] == '-';
}

static bool stands_before(const FoundDevice &a, const FoundDevice &b)
{
    if (is_ours(a) != is_ours(b)) return is_ours(a);
    if (a.rssi != b.rssi) return a.rssi > b.rssi;
    const int32_t later_ms = static_cast<int32_t>(a.last_heard_ms - b.last_heard_ms);
    if (later_ms != 0) return later_ms > 0;
    if (a.id.address != b.id.address) return a.id.address < b.id.address;
    return a.id.address_type < b.id.address_type;
}

ShownDevices shown_devices(FoundDevice *devices, size_t count, Show show)
{
    const auto has_name = [](const FoundDevice &device) { return device.has_name(); };
    ShownDevices shown;
    shown.devices = devices;
    shown.count = count;
    shown.all_count = count;
    shown.show = show;
    shown.named_count = static_cast<size_t>(std::count_if(devices, devices + count, has_name));
    if (show == Show::NamedOnly) {
        std::partition(devices, devices + count, has_name);
        shown.count = shown.named_count;
    }
    std::sort(devices, devices + shown.count, stands_before);
    return shown;
}

void write_more(const ShownDevices &shown, size_t rows, MoreText &text)
{
    text[0] = 0;
    if (shown.count <= rows) return;
    snprintf(text, sizeof(text), "Only %u of %u %s listed.", static_cast<unsigned>(rows), static_cast<unsigned>(shown.count),
             shown.show == Show::NamedOnly ? "named devices" : "devices");
}

const FoundDevice *ShownDevices::find(const DeviceId &id) const
{
    const FoundDevice *const end = devices + count;
    const FoundDevice *const found = std::find_if(devices, end, [&](const FoundDevice &d) { return d.id == id; });
    return found == end ? nullptr : found;
}

}   // namespace ble_scan
