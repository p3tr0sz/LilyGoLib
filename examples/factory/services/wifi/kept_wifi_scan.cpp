#include "kept_wifi_scan.h"

#include <algorithm>

bool KeptWifiScan::begin()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (result_.is_scanning) return false;
    result_.is_scanning = true;
    return true;
}

bool KeptWifiScan::begin_if_older(uint32_t now_ms, uint32_t age_ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (result_.is_scanning) return false;
    if (result_.outcome && now_ms - last_end_ms_ < age_ms) return false;
    result_.is_scanning = true;
    return true;
}

void KeptWifiScan::end(WifiScanEnd how, std::vector<WifiNetwork> &&found, long long utc_s, uint32_t now_ms)
{
    std::sort(found.begin(), found.end(), [](const WifiNetwork &a, const WifiNetwork &b) { return a.rssi > b.rssi; });
    std::lock_guard<std::mutex> lock(mutex_);
    result_.outcome = how;
    result_.is_scanning = false;
    last_end_ms_ = now_ms;
    if (how != WifiScanEnd::Complete) return;
    result_.networks.swap(found);
    result_.ended_at = utc_s;
}

KeptWifiNetworks KeptWifiScan::result() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return result_;
}

const char *wifi_scan_outcome(const std::optional<WifiScanEnd> &outcome)
{
    if (!outcome) return nullptr;
    switch (*outcome) {
    case WifiScanEnd::Complete: return "complete";
    case WifiScanEnd::Stopped: return "stopped";
    case WifiScanEnd::Failed: break;
    }
    return "failed";
}
