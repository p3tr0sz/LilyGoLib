#include "shared_wifi_scan.h"

#include "core/lifecycle/wait_within.h"
#include "wifi_scan_and_wait.h"

#include <new>

static constexpr std::chrono::milliseconds LOOK_EVERY(100);

WifiScanEnd SharedWifiScan::scan(std::vector<WifiNetwork> &found, const WifiScanHasToEnd &has_to_end)
{
    found.clear();
    std::unique_lock<std::mutex> lock(mutex_);
    if (is_running_) return wait_for_the_other(lock, found, has_to_end);
    is_running_ = true;
    lock.unlock();
    const WifiScanEnd end = run(found, has_to_end);
    hand_over(found, end);
    return end;
}

WifiScanEnd SharedWifiScan::run(std::vector<WifiNetwork> &found, const WifiScanHasToEnd &has_to_end)
{
    try {
        return wifi_scan_and_wait(radio_, clock_, found, has_to_end);
    } catch (const std::bad_alloc &) {
        radio_.forget();
        found.clear();
        return WifiScanEnd::Failed;
    }
}

void SharedWifiScan::hand_over(const std::vector<WifiNetwork> &found, WifiScanEnd end)
{
    std::lock_guard<std::mutex> lock(mutex_);
    last_end_ = end;
    try {
        if (waiting_ > 0) last_found_ = found;
    } catch (const std::bad_alloc &) {
        last_end_ = WifiScanEnd::Failed;    /* for those who wait */
    }
    is_running_ = false;
    scans_ended_++;
    changed_.notify_all();
}

WifiScanEnd SharedWifiScan::wait_for_the_other(std::unique_lock<std::mutex> &lock, std::vector<WifiNetwork> &found,
                                               const WifiScanHasToEnd &has_to_end)
{
    const unsigned before = scans_ended_;
    WifiScanEnd end = WifiScanEnd::Stopped;
    waiting_++;
    while (!has_to_end()) {
        if (!wait_within(LOOK_EVERY, changed_, lock, [&] { return scans_ended_ != before; })) continue;
        end = last_end_;
        try {
            if (end == WifiScanEnd::Complete) found = last_found_;
        } catch (const std::bad_alloc &) {
            end = WifiScanEnd::Failed;
        }
        break;
    }
    if (--waiting_ == 0) std::vector<WifiNetwork>().swap(last_found_);
    return end;
}
