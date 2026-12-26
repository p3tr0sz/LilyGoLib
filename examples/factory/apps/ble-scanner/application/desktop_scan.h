/**
 * @file  desktop_scan.h
 * @brief The scan of the desktop: one at a time, which later requests join, and its result, kept for whoever asks.
 */
#pragma once

#include "desktop_report.h"

#include <mutex>

namespace ble_scanner {

/* Any task. */
class DesktopScan {
public:
    static constexpr int SHORTEST_S = 1;
    static constexpr int LONGEST_S = 15;
    static constexpr int USUAL_S = 5;

    /* false: one is running already. After a true the caller scans, and calls finish() or give_up() whatever happens. */
    bool begin(int seconds);
    int seconds() const;

    /* The strongest device goes first. Takes no memory. */
    void finish(std::vector<DesktopDevice> &&found, long long now);

    /* An app on the watch has paused the scans: the last result stays. */
    void give_up();

    std::string report() const;             /* may throw std::bad_alloc */

private:
    mutable std::mutex mutex_;
    int seconds_ = USUAL_S;
    DesktopResult result_;
};

}   // namespace ble_scanner
