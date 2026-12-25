#include "scan_and_wait.h"

#include "steady_wait.h"

#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <new>

namespace {

typedef std::chrono::steady_clock Clock;

/* `found` has its memory before the scan starts: the Bluetooth task must not run out of it. */
class Collector final : public BluetoothScanListener {
public:
    explicit Collector(std::vector<StoredReport> &found) : found_(found) {}

    void heard(const BluetoothReport &report) noexcept override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (StoredReport *place = place_for(report)) store(report, *place);
    }

    void ended(ScanEnd how) noexcept override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        how_ = how;
        has_ended_ = true;
        changed_.notify_all();
    }

    /* false: Bluetooth was lost, or the end never came. */
    bool wait(std::chrono::milliseconds limit)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return steady_wait(changed_, lock, limit, [this] { return has_ended_; }) && how_ != ScanEnd::BluetoothLost;
    }

private:
    StoredReport *place_for(const BluetoothReport &report)
    {
        const auto known = std::find_if(found_.begin(), found_.end(), [&](const StoredReport &stored) {
            return stored.address == report.address && stored.address_type == report.address_type;
        });
        if (known != found_.end()) return &*known;
        if (found_.size() == found_.capacity()) return nullptr;
        found_.emplace_back();
        return &found_.back();
    }

    static void store(const BluetoothReport &report, StoredReport &stored)
    {
        stored.address = report.address;
        stored.address_type = report.address_type;
        stored.rssi = report.rssi;
        stored.is_connectable = report.is_connectable;
        stored.length = (uint8_t)std::min(report.length, StoredReport::MOST_BYTES);
        std::copy_n(report.data, stored.length, stored.data.begin());
    }

    std::vector<StoredReport> &found_;
    std::mutex mutex_;
    std::condition_variable changed_;
    ScanEnd how_ = ScanEnd::Finished;
    bool has_ended_ = false;
};

bool has_room(std::vector<StoredReport> &found, size_t devices)
{
    try {
        found = {};
        found.reserve(devices);
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

/* Waits for its turn. */
ScanStart start_when_free(BluetoothScanner &scanner, const BluetoothScanSettings &settings,
                          BluetoothScanListener &listener, std::chrono::milliseconds limit)
{
    const Clock::time_point give_up = Clock::now() + limit;
    for (;;) {
        const ScanStart result = scanner.start(settings, listener);
        if (result != ScanStart::Busy) return result;
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(give_up - Clock::now());
        if (left.count() <= 0 || !scanner.wait_until_free(left)) return ScanStart::Busy;
    }
}

}   // namespace

bool scan_and_wait(BluetoothScanner &scanner, const BluetoothScanSettings &settings, std::vector<StoredReport> &found,
                   const ScanWaits &waits)
{
    if (!has_room(found, settings.most_devices)) return false;
    Collector collector(found);
    if (start_when_free(scanner, settings, collector, waits.for_the_scanner) != ScanStart::Started) return false;
    const bool has_ended = collector.wait(std::chrono::milliseconds(settings.duration_ms) + waits.past_the_end);
    scanner.stop(collector);
    return has_ended;
}
