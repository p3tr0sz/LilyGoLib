#include "background_wifi_scan.h"

#include "services/background_scans/background_scans.h"

WifiScanEnd background_wifi_scan(SharedWifiScan &scanner, std::vector<WifiNetwork> &found)
{
    found.clear();
    const BackgroundScan scan;
    if (!scan) return WifiScanEnd::Stopped;
    const WifiScanEnd end = scanner.scan(found, [&scan] { return scan.is_broken_off(); });
    if (!scan.is_broken_off()) return end;
    found.clear();                          /* paused while it ended: what it found does not count */
    return WifiScanEnd::Stopped;
}
