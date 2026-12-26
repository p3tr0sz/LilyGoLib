#include "scan_and_wait.h"

#include "core/time/steady_wait.h"

#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <new>

namespace {

typedef std::chrono::steady_clock Clock;
using std::chrono::milliseconds;

constexpr milliseconds LOOK_EVERY(100);

/* Waits in short steps, to ask in between. false: the limit passed first, or it has to end. */
template <typename WaitUpTo>
bool wait_unless_it_has_to_end(milliseconds limit, const HasToEnd &has_to_end, WaitUpTo wait_up_to)
{
    const Clock::time_point give_up = Clock::now() + limit;
    while (!has_to_end || !has_to_end()) {
        const auto left = std::chrono::ceil<milliseconds>(give_up - Clock::now());
        if (wait_up_to(std::clamp(left, milliseconds(0), LOOK_EVERY))) return true;
        if (left <= LOOK_EVERY) return false;
    }
    return false;
}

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

    /* An end that never comes is a failure too. */
    WaitedScan wait(milliseconds limit, const HasToEnd &has_to_end)
    {
        const auto has_ended = [this](milliseconds step) { return has_ended_within(step); };
        if (!wait_unless_it_has_to_end(limit, has_to_end, has_ended)) return WaitedScan::Failed;
        if (how_ == ScanEnd::Finished) return WaitedScan::Complete;
        return how_ == ScanEnd::TakenOver ? WaitedScan::TakenOver : WaitedScan::Failed;
    }

private:
    bool has_ended_within(milliseconds limit)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return steady_wait(changed_, lock, limit, [this] { return has_ended_; });
    }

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

/* Waits for its turn. false: it did not start. */
bool start_when_free(BluetoothScanner &scanner, const BluetoothScanSettings &settings, BluetoothScanListener &listener,
                     milliseconds limit, const HasToEnd &has_to_end)
{
    const Clock::time_point give_up = Clock::now() + limit;
    while (!has_to_end || !has_to_end()) {
        const ScanStart result = scanner.start(settings, listener);
        if (result != ScanStart::Busy) return result == ScanStart::Started;
        const auto left = std::chrono::duration_cast<milliseconds>(give_up - Clock::now());
        const auto is_free = [&](milliseconds step) { return scanner.wait_until_free(step); };
        if (left.count() <= 0 || !wait_unless_it_has_to_end(left, has_to_end, is_free)) return false;
    }
    return false;
}

}   // namespace

WaitedScan scan_and_wait(BluetoothScanner &scanner, const BluetoothScanSettings &settings,
                         std::vector<StoredReport> &found, const ScanWaits &waits, const HasToEnd &has_to_end)
{
    if (!has_room(found, settings.most_devices)) return WaitedScan::Failed;
    Collector collector(found);
    if (!start_when_free(scanner, settings, collector, waits.for_the_scanner, has_to_end)) return WaitedScan::Failed;
    const WaitedScan end = collector.wait(milliseconds(settings.duration_ms) + waits.past_the_end, has_to_end);
    scanner.stop(collector);
    return end;
}
