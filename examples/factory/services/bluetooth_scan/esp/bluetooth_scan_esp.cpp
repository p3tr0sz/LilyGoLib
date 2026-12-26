/**
 * @file  bluetooth_scan_esp.cpp
 * @brief The watch's scanner: NimBLE, with the shared scanner on top (scan_radio.h).
 *
 * NimBLE has one scan object, keeps its results in it and calls back on its host task. Clearing the results or
 * starting again while that task still works on a report would pull them away under it. So cancel() waits until the
 * host task has worked off what was queued.
 */
#ifdef ARDUINO

#include "../no_radio.h"
#include "../scan_end.h"
#include "../shared_scanner.h"

#include <NimBLEDevice.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <nimconfig.h>

#if CONFIG_BT_ENABLED && CONFIG_BT_NIMBLE_ROLE_OBSERVER

#if defined(USING_NIMBLE_ARDUINO_HEADERS)
#include <nimble/nimble/host/include/host/ble_hs.h>
#include <nimble/porting/nimble/include/nimble/nimble_port.h>
#else
#include <host/ble_hs.h>
#include <nimble/nimble_port.h>
#endif

namespace {

constexpr uint16_t EVERY_MS = 100;
constexpr TickType_t HOST_TASK_LIMIT = pdMS_TO_TICKS(500);

/* Passes NimBLE's callbacks on, without allocating: a failed allocation on the host task restarts the watch. */
class Callbacks final : public NimBLEScanCallbacks {
public:
    void expect(uint32_t scan, ScanRadioEvents &events)
    {
        events_ = &events;
        scan_ = scan;
    }

    void onDiscovered(const NimBLEAdvertisedDevice *device) override { pass_on(*device, BluetoothReport::Kind::First); }
    void onResult(const NimBLEAdvertisedDevice *device) override { pass_on(*device, BluetoothReport::Kind::Complete); }

    /* NimBLE's state is asked right here, because it is another one a moment later (scan_end.h). */
    void onScanEnd(const NimBLEScanResults &, int reason) override
    {
        const ScanEnd how = scan_end(reason, host_state());
        NimBLEDevice::getScan()->clearResults();    /* or it keeps them until the next scan */
        if (events_) events_.load()->radio_ended(scan_, how);
    }

private:
    static HostState host_state()
    {
        if (!ble_hs_is_enabled()) return HostState::Stopping;
        return ble_hs_synced() ? HostState::Working : HostState::Resetting;
    }

    void pass_on(const NimBLEAdvertisedDevice &device, BluetoothReport::Kind kind)
    {
        if (!events_) return;
        BluetoothReport report;
        report.kind = kind;
        const uint8_t *address = device.getAddress().getVal();      /* lowest byte first */
        for (size_t i = 0; i < report.address.size(); i++) report.address[i] = address[report.address.size() - 1 - i];
        report.address_type = device.getAddressType();
        report.rssi = device.getRSSI();
        report.is_connectable = device.isConnectable();
        report.is_scannable = device.isScannable();
        report.is_legacy = device.isLegacyAdvertisement();
        report.advertised_bytes = device.getAdvLength();
        report.data = device.getPayload().data();
        report.length = device.getPayload().size();
        events_.load()->radio_heard(scan_, report);
    }

    std::atomic<ScanRadioEvents *> events_{ nullptr };
    std::atomic<uint32_t> scan_{ 0 };
};

class NimbleRadio final : public ScanRadio {
public:
    NimbleRadio() : caught_up_(xSemaphoreCreateBinaryStatic(&caught_up_memory_))
    {
        ble_npl_event_init(&mark_, mark_reached, caught_up_);
    }

    bool is_in_this_build() const override { return true; }

    ScanStart start(uint32_t scan_number, const BluetoothScanSettings &settings, ScanRadioEvents &events) override
    {
        if (!NimBLEDevice::isInitialized()) return ScanStart::BluetoothOff;
        if (!host_task_catches_up()) return ScanStart::Failed;
        callbacks_.expect(scan_number, events);
        NimBLEScan &scan = *NimBLEDevice::getScan();
        scan.setScanCallbacks(&callbacks_, false);
        scan.setActiveScan(settings.mode == ScanMode::Active);
        scan.setInterval(EVERY_MS);
        scan.setWindow(settings.listening_ms);
        scan.setMaxResults(settings.most_devices);
        scan.setScanResponseTimeout(settings.answer_ms);
        return scan.start(settings.duration_ms, false, true) ? ScanStart::Started : ScanStart::Failed;
    }

    void cancel() override
    {
        if (!NimBLEDevice::isInitialized()) return;
        NimBLEScan &scan = *NimBLEDevice::getScan();
        if (scan.isScanning()) scan.stop();
        if (host_task_catches_up() && !scan.isScanning()) scan.clearResults();
    }

private:
    static void mark_reached(ble_npl_event *event)
    {
        xSemaphoreGive(static_cast<SemaphoreHandle_t>(ble_npl_event_get_arg(event)));
    }

    /* Puts a mark at the end of the host task's queue and waits for it. false: the task is stuck. */
    bool host_task_catches_up()
    {
        ble_npl_eventq *queue = nimble_port_get_dflt_eventq();
        if (!has_space(*queue)) return false;
        xSemaphoreTake(caught_up_, 0);      /* of an earlier mark that came too late */
        ble_npl_eventq_put(queue, &mark_);
        if (xSemaphoreTake(caught_up_, HOST_TASK_LIMIT) == pdTRUE) return true;
        ble_npl_eventq_remove(queue, &mark_);       /* or it could never be put into a queue again */
        return false;
    }

    /* Putting something into a full queue would wait without a limit. */
    static bool has_space(const ble_npl_eventq &queue)
    {
        for (TickType_t waited = 0; waited < HOST_TASK_LIMIT; waited++) {
            if (uxQueueSpacesAvailable(queue.q) > 0) return true;
            vTaskDelay(1);
        }
        return false;
    }

    Callbacks callbacks_;
    StaticSemaphore_t caught_up_memory_;
    SemaphoreHandle_t caught_up_;
    ble_npl_event mark_;
};

}   // namespace

typedef NimbleRadio Radio;

#else

typedef NoRadio Radio;

#endif /* CONFIG_BT_NIMBLE_ROLE_OBSERVER */

BluetoothScanner &bluetooth_scanner()
{
    static Radio radio;
    static SharedScanner scanner(radio);
    return scanner;
}

#endif /* ARDUINO */
