#include "device_details.h"

#include "device_text.h"

#include <algorithm>
#include <inttypes.h>
#include <cstdio>

namespace ble_scan {

typedef DeviceDetails::Text Text;

static const char *address_type_name(uint8_t type)
{
    switch (type) {
    case 0: return "Public";
    case 1: return "Random";
    case 2: return "RPA Public";
    case 3: return "RPA Random";
    default: return "Unknown";
    }
}

static void write_address_line(const FoundDevice &device, Text &text)
{
    AddressText address;
    write_address(device.id, address);
    snprintf(text, sizeof(text), "%s  %s", address, address_type_name(device.id.address_type));
}

static void write_signal_line(const FoundDevice &device, Text &text)
{
    SignalText signal;
    write_signal(device.rssi, signal);
    if (device.has_tx_power) snprintf(text, sizeof(text), "%s  TX %d", signal, device.tx_power);
    else snprintf(text, sizeof(text), "%s", signal);
}

/* "3 scans, 5s ago": short, as the S3 has room for half of a line. The 0 of a device whose first report found no place in
 * the list would be wrong. */
static void write_seen_line(const FoundDevice &device, uint32_t now_ms, Text &text)
{
    const uint32_t scans = std::max<uint32_t>(device.scans_heard_in, 1);
    snprintf(text, sizeof(text), "%" PRIu32 " %s, %" PRIu32 "s ago", scans, scans == 1 ? "scan" : "scans",
             seconds_since_heard(device, now_ms));
}

static void write_service_line(const FoundDevice &device, Text &text)
{
    if (device.service_count > 1) {
        snprintf(text, sizeof(text), "%s +%d", device.first_service, device.service_count - 1);
    } else if (device.service_count == 1) {
        snprintf(text, sizeof(text), "%s", device.first_service);
    }
}

/* "0x004C  4C 00 12 19 00 10 02 01 05 FF ...": the maker's number, which is the first two bytes, then the bytes. */
static void write_maker_line(const FoundDevice &device, Text &text)
{
    if (!device.maker_data_size) return;
    const auto &data = device.maker_data;
    int length = device.maker_data_size >= 2 ? snprintf(text, sizeof(text), "0x%02X%02X ", data[1], data[0])
                                             : snprintf(text, sizeof(text), "Raw ");
    const size_t shown = std::min<size_t>(device.maker_data_size, data.size());
    for (size_t i = 0; i < shown; i++) length += snprintf(text + length, sizeof(text) - length, " %02X", data[i]);
    if (device.maker_data_size > shown) snprintf(text + length, sizeof(text) - length, " ...");
}

static void write_advertisement_line(const FoundDevice &device, Text &text)
{
    const int length = snprintf(text, sizeof(text), "%u bytes", device.advertised_bytes);
    if (device.has_appearance) snprintf(text + length, sizeof(text) - length, "  appearance 0x%04X", device.appearance);
}

DeviceDetails details_of(const FoundDevice *device, uint32_t now_ms)
{
    DeviceDetails details;
    for (Text &text : details.texts) snprintf(text, sizeof(text), "--");
    if (!device) return details;

    snprintf(details[Detail::Name], sizeof(Text), "%s", device->has_name() ? device->name : "<unnamed>");
    write_address_line(*device, details[Detail::Address]);
    write_signal_line(*device, details[Detail::Signal]);
    KindText kind;
    write_kind(*device, kind);
    snprintf(details[Detail::Type], sizeof(Text), "%s", kind);
    write_seen_line(*device, now_ms, details[Detail::Seen]);
    write_service_line(*device, details[Detail::Service]);
    write_maker_line(*device, details[Detail::MakerData]);
    write_advertisement_line(*device, details[Detail::Advertisement]);
    return details;
}

}   // namespace ble_scan
