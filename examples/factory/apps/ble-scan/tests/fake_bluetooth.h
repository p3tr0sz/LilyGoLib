/**
 * @file  fake_bluetooth.h
 * @brief A Bluetooth scanner that hears what the test says, a clock the test moves, and options that stay in memory.
 */
#pragma once

#include "apps/ble-scan/application/scanner.h"

#include <functional>
#include <string>
#include <vector>

namespace ble_scan {

class FakeBluetooth final : public BluetoothScanner {
public:
    ScanStart start(const BluetoothScanSettings &with, BluetoothScanListener &to) override
    {
        log += "start ";
        settings = with;
        if (result == ScanStart::Started) listener = &to;
        if (during_start) during_start();
        return result;
    }

    void stop(BluetoothScanListener &of) override
    {
        log += listener == &of ? "stop " : "";
        if (listener == &of) listener = nullptr;
        if (during_stop) during_stop();
    }

    bool wait_until_free(std::chrono::milliseconds) override { return !listener; }
    bool is_in_this_build() const override { return is_built_in; }

    /* One advertisement: the first report and the complete one, as NimBLE gives them. Nobody hears it when no scan
     * runs, as with the real one. */
    void hear(uint8_t last_address_byte, const std::string &name = "", int8_t rssi = -50)
    {
        BluetoothReport report;
        report.address = { 0xc8, 0x2b, 0x96, 0x11, 0x04, last_address_byte };
        report.rssi = rssi;
        report.is_connectable = true;
        std::vector<uint8_t> data;
        if (!name.empty()) {
            data = { static_cast<uint8_t>(name.size() + 1), 0x09 };
            data.insert(data.end(), name.begin(), name.end());
        }
        report.data = data.data();
        report.length = data.size();
        report.advertised_bytes = static_cast<uint16_t>(data.size());
        report.kind = BluetoothReport::Kind::First;
        if (listener) listener->heard(report);
        report.kind = BluetoothReport::Kind::Complete;
        if (listener) listener->heard(report);
    }

    void end(ScanEnd how = ScanEnd::Finished)
    {
        BluetoothScanListener *told = listener;
        listener = nullptr;
        if (told) told->ended(how);
    }

    bool is_scanning() const { return listener; }

    bool is_built_in = true;
    ScanStart result = ScanStart::Started;
    std::function<void()> during_start;
    std::function<void()> during_stop;
    BluetoothScanSettings settings;
    BluetoothScanListener *listener = nullptr;
    std::string log;
};

class FakeStore final : public ScanOptionsStore {
public:
    std::optional<ScanOptions> load() const override
    {
        if (!is_readable) return std::nullopt;
        return options;
    }
    void save(const ScanOptions &with) override { options = with; }

    ScanOptions options;
    bool is_readable = true;
};

inline uint32_t &fake_now()
{
    static uint32_t now = 1000;
    return now;
}

/* Room for exactly the devices the app declares, so the address sanitizer sees one too many. */
struct FakeMemory {
    std::vector<FoundDevice> heard = std::vector<FoundDevice>(DeviceList::MOST);
    std::vector<FoundDevice> shown = std::vector<FoundDevice>(DeviceList::MOST);

    ScannerMemory get() { return { heard.data(), shown.data() }; }
};

}   // namespace ble_scan
