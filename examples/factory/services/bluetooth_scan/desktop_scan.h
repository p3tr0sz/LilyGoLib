/**
 * @file  desktop_scan.h
 * @brief The Bluetooth scan of the desktop: one at a time, which later requests join, and its result, kept for whoever
 *        asks. It goes on and stays while no app is open, so it belongs to no app. Public with bluetooth_scan.h.
 */
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct DesktopBluetoothDevice {
    std::string address;
    std::string name;                       /* as advertised: any bytes at all */
    std::string maker_data;                 /* hex */
    int rssi = 0;
    bool is_connectable = false;
    std::vector<std::string> services;
};

enum class DesktopScanOutcome : uint8_t {
    None,           /* no scan has ended yet */
    Complete,       /* the result is its own, maybe without a device */
    Stopped,        /* by an app on the watch */
    Failed,
};

struct DesktopScanResult {
    bool is_scanning = false;
    DesktopScanOutcome outcome = DesktopScanOutcome::None;      /* of the last scan that ended */
    long long ended_at = 0;                 /* the last complete scan, UTC seconds; 0: there was none yet */
    std::vector<DesktopBluetoothDevice> devices;    /* the last complete scan's, the strongest first */
};

/* Any task. */
class DesktopBluetoothScan {
public:
    static constexpr int SHORTEST_S = 1;
    static constexpr int LONGEST_S = 15;
    static constexpr int USUAL_S = 5;

    /* false: one is running already. After a true the caller scans, and calls finish(), stop() or fail() whatever happens. */
    bool begin(int seconds);
    int seconds() const;

    /* Takes no memory. */
    void finish(std::vector<DesktopBluetoothDevice> &&found, long long now);

    /* The last result stays, with its time. */
    void stop();                            /* an app on the watch ended the scan */
    void fail();

    /* What `reader` makes of the result. It holds up the scan, so it does nothing else. */
    template <typename Reader> auto read(Reader reader) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return reader(result_);
    }

private:
    void end_without_result(DesktopScanOutcome outcome);

    mutable std::mutex mutex_;
    int seconds_ = USUAL_S;
    DesktopScanResult result_;
};

DesktopBluetoothScan &desktop_bluetooth_scan();
