/**
 * @file  fake_radio.h
 * @brief A radio that receives what the test says, and listeners that remember what they heard.
 */
#pragma once

#include "services/bluetooth_scan/shared_scanner.h"

#include <functional>
#include <string>

inline BluetoothReport report_of(uint8_t last_address_byte, int8_t rssi = -50)
{
    BluetoothReport report;
    report.address[5] = last_address_byte;
    report.rssi = rssi;
    return report;
}

class FakeRadio final : public ScanRadio {
public:
    bool is_in_this_build() const override { return is_built_in; }

    ScanStart start(uint32_t scan, const BluetoothScanSettings &with, ScanRadioEvents &to) override
    {
        log += "start ";
        this->scan = scan;
        settings = with;
        events = &to;
        if (during_start) during_start();
        return result;
    }

    void cancel() override
    {
        log += "cancel ";
        if (during_cancel) during_cancel();
    }

    void hear(uint8_t address) { hear_in(scan, address); }
    void hear_in(uint32_t of_scan, uint8_t address) { events->radio_heard(of_scan, report_of(address)); }
    void end(ScanEnd how = ScanEnd::Finished) { events->radio_ended(scan, how); }

    bool is_built_in = true;
    ScanStart result = ScanStart::Started;
    std::function<void()> during_start;
    std::function<void()> during_cancel;
    std::string log;
    uint32_t scan = 0;
    BluetoothScanSettings settings;
    ScanRadioEvents *events = nullptr;
};

class FakeListener final : public BluetoothScanListener {
public:
    void heard(const BluetoothReport &report) noexcept override
    {
        log += std::to_string(report.address[5]) + " ";
        if (during_heard) during_heard();
    }

    void ended(ScanEnd how) noexcept override
    {
        switch (how) {
        case ScanEnd::Finished:     log += "finished "; break;
        case ScanEnd::TakenOver:    log += "taken over "; break;
        case ScanEnd::Interrupted:  log += "interrupted "; break;
        case ScanEnd::BluetoothOff: log += "bluetooth off "; break;
        }
        if (during_ended) during_ended();
    }

    std::string log;
    std::function<void()> during_heard;
    std::function<void()> during_ended;
};

inline BluetoothScanSettings for_the_app()
{
    BluetoothScanSettings settings;
    settings.who = ScanFor::OpenApp;
    return settings;
}
