/**
 * @file  scanner.h
 * @brief What a person does with the scanner: it scans when it opens and then again and again, keeps the devices it
 *        hears, and can be told to scan now, to forget them, or to work in another way.
 *
 * Everything here runs on the UI thread, but heard() and ended() on the Bluetooth task: they put what they get
 * under mutex_, and tick() fetches it. The scanner is never started or stopped while the mutex is held, because
 * both wait for the Bluetooth task (services/bluetooth_scan/bluetooth_scan.h).
 */
#pragma once

#include "apps/ble-scan/domain/device_list.h"
#include "apps/ble-scan/domain/shown_devices.h"
#include "core/app/typed_buffer.h"
#include "core/time/clock.h"
#include "scan_options_store.h"
#include "scan_status.h"
#include "services/bluetooth_scan/bluetooth_scan.h"

#include <mutex>
#include <optional>

namespace ble_scan {

/* What the app declares: the devices the Bluetooth task fills in, and the screen's copy of them. */
inline constexpr TypedBuffer<FoundDevice> HEARD_DEVICES = { 0, "device list", DeviceList::MOST, MemoryKind::Large };
inline constexpr TypedBuffer<FoundDevice> SHOWN_DEVICES = { 1, "device list copy", DeviceList::MOST, MemoryKind::Large };

/* What the app gets from outside. All of it outlives the Scanner. */
struct ScannerParts {
    BluetoothScanner &bluetooth;
    const ScanOptionsStore &store;
    Clock now;
    const AppMemory &memory;    /* with the two buffers above */
    Letters letters;            /* for the names */
};

class Scanner final : private BluetoothScanListener {
public:
    static constexpr uint32_t TICK_MS = 500;

    explicit Scanner(const ScannerParts &parts);

    /* Ends a running scan, from any state; nothing is heard any more. How long: BluetoothScanner::stop(). */
    ~Scanner();
    Scanner(const Scanner &) = delete;
    Scanner &operator=(const Scanner &) = delete;

    /* false: this build has no Bluetooth scan. Then nothing but the status ever changes. */
    bool can_scan() const { return bluetooth_.is_in_this_build(); }

    void open();                /* the first scan */
    void scan_now();
    void clear();               /* and scans */
    void tick();                /* every TICK_MS */

    const ScanOptions &options() const { return options_; }
    void change_options(const ScanOptions &wanted);

    StatusLine status() const { return status_line(status_, counted_all_, counted_named_); }
    ScanStatus last_status() const { return status_; }
    const char *scan_line() const { return scan_line_; }        /* "": no scan so far */
    bool is_scanning() const { return is_scanning_; }
    uint32_t now_ms() const { return now_(); }

    /* As of the last tick. The next one moves the devices, so nobody keeps a pointer to one. */
    const ShownDevices &shown() const { return shown_; }

    /* Rows that move under a finger are hard to hit, so the list is drawn again only when this is true. */
    bool is_list_due() const;
    void list_drawn();
    const char *empty_list_text() const;                        /* in place of the rows when none is shown */

    void select(const DeviceId &id) { selected_ = id; }
    const FoundDevice *selected() const;                        /* nullptr: none, or it is not shown */
    const FoundDevice *selected_or_first();                     /* the first is the selected one from then on */

private:
    struct End {
        ScanEnd how;
        uint32_t at_ms;
    };

    void heard(const BluetoothReport &report) noexcept override;
    void ended(ScanEnd how) noexcept override;

    void start();
    void say_not_started(ScanStart why);
    BluetoothScanSettings settings() const;
    void scan_again_in(uint32_t from_ms, uint32_t delay_ms);
    std::optional<End> end_of_scan();
    std::optional<End> take_end();
    void finish(const End &end);
    void fetch_devices();
    void show_status(ScanStatus status);
    void mode_changed();
    void auto_refresh_changed();
    void filter_changed();
    void interval_changed();

    BluetoothScanner &bluetooth_;
    const ScanOptionsStore &store_;
    const Clock now_;
    const Letters letters_;

    std::mutex mutex_;                  /* for these three */
    BufferObjects<FoundDevice> places_;
    DeviceList devices_;                /* in these places */
    std::optional<End> end_;

    BufferObjects<FoundDevice> copy_;
    ShownDevices shown_;
    const std::optional<ScanOptions> saved_;    /* at the start; none: they could not be read, and are not saved over */
    ScanOptions options_;
    ScanPlan plan_;
    std::optional<DeviceId> selected_;
    bool is_scanning_ = false;
    uint32_t started_ms_ = 0;
    ScanStatus status_ = ScanStatus::Scanning;
    size_t counted_all_ = 0;            /* when the status was set */
    size_t counted_named_ = 0;
    ScanLine scan_line_ = {};
    bool has_changed_ = true;           /* the list, since it was drawn */
    bool is_list_wanted_ = false;
    uint32_t list_drawn_ms_ = 0;
};

}   // namespace ble_scan
