#include "scan_status.h"

#include <inttypes.h>
#include <cstdio>

namespace ble_scan {

struct Words {
    const char *text;
    Tone tone;
};

static Words words_for(ScanStatus status)
{
    switch (status) {
    case ScanStatus::Scanning:        return { "Scanning...", Tone::Quiet };
    case ScanStatus::Found:           break;            /* with numbers, see status_line() */
    case ScanStatus::NoDevices:       return { "Scan complete. No devices.", Tone::Warning };
    case ScanStatus::OnlyUnnamed:     return { "Scan complete. Unnamed devices hidden.", Tone::Warning };
    case ScanStatus::BluetoothOff:    return { "Bluetooth is off.", Tone::Error };
    case ScanStatus::Unavailable:     return { "Scanner unavailable.", Tone::Error };
    case ScanStatus::FailedToStart:   return { "Scan failed to start.", Tone::Error };
    case ScanStatus::Interrupted:     return { "Scan interrupted.", Tone::Error };
    case ScanStatus::SettingsUpdated: return { "Scan settings updated.", Tone::Quiet };
    case ScanStatus::IntervalUpdated: return { "Scan interval updated.", Tone::Quiet };
    case ScanStatus::AutoRefreshOn:   return { "Auto refresh on.", Tone::Quiet };
    case ScanStatus::AutoRefreshOff:  return { "Auto refresh off.", Tone::Quiet };
    case ScanStatus::Ready:           return { "Ready.", Tone::Quiet };
    case ScanStatus::NamedOnly:       return { "Showing named devices only.", Tone::Quiet };
    case ScanStatus::AllDevices:      return { "Showing all devices.", Tone::Quiet };
    case ScanStatus::NotInThisBuild:  return { "Bluetooth scanning isn't in this build", Tone::Warning };
    case ScanStatus::DemoScan:        return { "Demo scan ready.", Tone::Good };
    case ScanStatus::DemoCleared:     return { "Demo list cleared.", Tone::Quiet };
    }
    return { "", Tone::Quiet };
}

StatusLine status_line(ScanStatus status, size_t all_count, size_t named_count)
{
    const Words words = words_for(status);
    StatusLine line;
    line.tone = words.tone;
    if (status == ScanStatus::Found) {
        snprintf(line.text, sizeof(line.text), "%u found, %u named", static_cast<unsigned>(all_count),
                 static_cast<unsigned>(named_count));
    } else {
        snprintf(line.text, sizeof(line.text), "%s", words.text);
    }
    return line;
}

static const char *mode_name(const ScanOptions &options)
{
    return options.is_active ? "active" : "passive";
}

void write_running(const ScanOptions &options, ScanLine &line)
{
    snprintf(line, sizeof(line), "%" PRIu32 "s %s scan / %" PRIu32 "s period", SCAN_MS / 1000, mode_name(options),
             interval_ms(options.every) / 1000);
}

void write_retry(const ScanPlan &plan, uint32_t now_ms, ScanLine &line)
{
    snprintf(line, sizeof(line), "Retry in %" PRIu32 "s", plan.seconds_left(now_ms));
}

void write_waiting(const ScanOptions &options, const ScanPlan &plan, uint32_t now_ms, ScanLine &line)
{
    if (plan.has_next()) {
        snprintf(line, sizeof(line), "Next scan in %" PRIu32 "s", plan.seconds_left(now_ms));
    } else {
        snprintf(line, sizeof(line), "%" PRIu32 "s %s scan", SCAN_MS / 1000, mode_name(options));
    }
}

}   // namespace ble_scan
