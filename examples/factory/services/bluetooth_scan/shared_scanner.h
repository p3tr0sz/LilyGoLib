/**
 * @file  shared_scanner.h
 * @brief Who may use the radio, and who hears what it receives (bluetooth_scan.h).
 *
 * mutex_ guards the members for a moment and is never held during a call to the radio or a listener. What takes longer
 * is a turn, and others wait for it:
 *  - is_radio_taken_: one task starts or cancels a scan. The Bluetooth task never waits for this, so NimBLE can finish.
 *  - told_: a listener is being called. stop() and start() wait for it, holding no lock.
 */
#pragma once

#include "scan_radio.h"

#include <condition_variable>
#include <mutex>

class SharedScanner final : public BluetoothScanner, private ScanRadioEvents {
public:
    explicit SharedScanner(ScanRadio &radio) : radio_(radio) {}
    SharedScanner(const SharedScanner &) = delete;
    SharedScanner &operator=(const SharedScanner &) = delete;

    ScanStart start(const BluetoothScanSettings &settings, BluetoothScanListener &listener) override;
    void stop(BluetoothScanListener &listener) override;
    bool wait_until_free(std::chrono::milliseconds limit) override;
    bool is_in_this_build() const override { return radio_.is_in_this_build(); }

private:
    typedef std::unique_lock<std::mutex> Lock;

    void radio_heard(uint32_t scan, const BluetoothReport &report) override;
    void radio_ended(uint32_t scan, ScanEnd how) override;

    bool begin_telling(Lock &lock, uint32_t scan);
    void end_telling();
    BluetoothScanListener *dismiss(Lock &lock);
    void take_radio_from(BluetoothScanListener *before, const BluetoothScanListener &next);
    void give_radio_back();

    ScanRadio &radio_;
    std::mutex mutex_;
    std::condition_variable changed_;
    BluetoothScanListener *listener_ = nullptr;     /* of the running scan; nullptr: none runs */
    BluetoothScanListener *told_ = nullptr;         /* being called right now */
    ScanFor who_ = ScanFor::Background;
    uint32_t scan_ = 0;                             /* number of the running scan; anything older is dropped */
    bool is_radio_taken_ = false;
};
