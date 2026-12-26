#include "device_text.h"

#include <inttypes.h>
#include <cstdio>

namespace ble_scanner {

void write_address(const DeviceId &id, AddressText &text)
{
    const auto &a = id.address;
    snprintf(text, sizeof(text), "%02x:%02x:%02x:%02x:%02x:%02x", a[0], a[1], a[2], a[3], a[4], a[5]);
}

void write_kind(const FoundDevice &device, KindText &text)
{
    const char *does = "Beacon";
    if (device.is_connectable) does = device.is_scannable ? "Conn Scan" : "Conn";
    else if (device.is_scannable) does = "Scan";
    snprintf(text, sizeof(text), "%s %s", does, device.is_legacy ? "Legacy" : "Ext");
}

void write_signal(int8_t rssi, SignalText &text)
{
    snprintf(text, sizeof(text), "%d dBm", rssi);
}

uint32_t seconds_since_heard(const FoundDevice &device, uint32_t now_ms)
{
    const int32_t ms = static_cast<int32_t>(now_ms - device.last_heard_ms);
    return ms > 0 ? static_cast<uint32_t>(ms) / 1000 : 0;
}

RowTexts watch_row(const FoundDevice &device, uint32_t now_ms)
{
    AddressText address;
    KindText kind;
    write_address(device.id, address);
    write_kind(device, kind);
    RowTexts row;
    snprintf(row.title, sizeof(row.title), "%s", device.has_name() ? device.name : address);
    snprintf(row.detail, sizeof(row.detail), "%s \xC2\xB7 %" PRIu32 "s ago", kind, seconds_since_heard(device, now_ms));
    write_signal(device.rssi, row.signal);
    return row;
}

RowTexts board_row(const FoundDevice &device, uint32_t now_ms)
{
    AddressText address;
    KindText kind;
    write_address(device.id, address);
    write_kind(device, kind);
    RowTexts row;
    snprintf(row.title, sizeof(row.title), "%s", device.has_name() ? device.name : "<unnamed>");
    snprintf(row.detail, sizeof(row.detail), "%s  %s  %" PRIu32 "s", address, kind, seconds_since_heard(device, now_ms));
    write_signal(device.rssi, row.signal);
    return row;
}

}   // namespace ble_scanner
