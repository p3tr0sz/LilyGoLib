#include "desktop_scan.h"

#include <algorithm>

bool DesktopBluetoothScan::begin(int seconds)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (result_.is_scanning) return false;
    result_.is_scanning = true;
    seconds_ = seconds;
    return true;
}

int DesktopBluetoothScan::seconds() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return seconds_;
}

void DesktopBluetoothScan::finish(std::vector<DesktopBluetoothDevice> &&found, long long now)
{
    std::sort(found.begin(), found.end(),
              [](const DesktopBluetoothDevice &a, const DesktopBluetoothDevice &b) { return a.rssi > b.rssi; });
    std::lock_guard<std::mutex> lock(mutex_);
    result_.devices.swap(found);
    result_.ended_at = now;
    result_.outcome = DesktopScanOutcome::Complete;
    result_.is_scanning = false;
}

void DesktopBluetoothScan::stop() { end_without_result(DesktopScanOutcome::Stopped); }

void DesktopBluetoothScan::fail() { end_without_result(DesktopScanOutcome::Failed); }

void DesktopBluetoothScan::end_without_result(DesktopScanOutcome outcome)
{
    std::lock_guard<std::mutex> lock(mutex_);
    result_.outcome = outcome;
    result_.is_scanning = false;
}

DesktopBluetoothScan &desktop_bluetooth_scan()
{
    static DesktopBluetoothScan scan;
    return scan;
}
