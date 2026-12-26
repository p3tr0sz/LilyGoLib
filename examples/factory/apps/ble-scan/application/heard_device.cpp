#include "heard_device.h"

#include <algorithm>

namespace ble_scan {

static_assert(FoundDevice::SERVICE_SIZE == BluetoothUuid::TEXT_SIZE, "holds every service as text");

static void read_extras(const Advertisement &advertisement, FoundDevice &device)
{
    device.set_maker_data(advertisement.maker_data());
    device.service_count = static_cast<uint8_t>(std::min<size_t>(advertisement.service_count(), UINT8_MAX));
    if (device.service_count) advertisement.service(0).write_text(device.first_service);
    device.has_appearance = advertisement.find_appearance(device.appearance);
}

FoundDevice heard_device(const BluetoothReport &report, uint32_t now_ms, Letters letters)
{
    const Advertisement advertisement(report.data, report.length);
    FoundDevice device;
    device.id = { report.address, report.address_type };
    device.rssi = report.rssi;
    device.is_connectable = report.is_connectable;
    device.is_scannable = report.is_scannable;
    device.is_legacy = report.is_legacy;
    device.advertised_bytes = report.advertised_bytes;
    device.last_heard_ms = now_ms;
    device.set_name(advertisement.name(), letters);
    device.has_tx_power = advertisement.find_tx_power(device.tx_power);
    /* A scan reports each device twice (bluetooth_scan.h). It counts once, and is only complete the second time. With more
     * than 100 devices around, a scan can report one again, and it counts twice. */
    if (report.kind == BluetoothReport::Kind::First) device.scans_heard_in = 1;
    else read_extras(advertisement, device);
    return device;
}

}   // namespace ble_scan
