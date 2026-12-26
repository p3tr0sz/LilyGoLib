#include "desktop_scan.h"

#include <algorithm>

namespace ble_scan {

bool DesktopScan::begin(int seconds)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (result_.is_scanning) return false;
    result_.is_scanning = true;
    seconds_ = seconds;
    return true;
}

int DesktopScan::seconds() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return seconds_;
}

void DesktopScan::finish(std::vector<DesktopDevice> &&found, long long now)
{
    std::sort(found.begin(), found.end(), [](const DesktopDevice &a, const DesktopDevice &b) { return a.rssi > b.rssi; });
    std::lock_guard<std::mutex> lock(mutex_);
    result_.devices.swap(found);
    result_.ended_at = now;
    result_.outcome = DesktopOutcome::Complete;
    result_.is_scanning = false;
}

void DesktopScan::stop() { end_without_result(DesktopOutcome::Stopped); }

void DesktopScan::fail() { end_without_result(DesktopOutcome::Failed); }

void DesktopScan::end_without_result(DesktopOutcome outcome)
{
    std::lock_guard<std::mutex> lock(mutex_);
    result_.outcome = outcome;
    result_.is_scanning = false;
}

std::string DesktopScan::report() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return desktop_report(result_);
}

}   // namespace ble_scan
