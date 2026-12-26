/**
 * @file  shared_wifi_scan.h
 * @brief The Wi-Fi scans of the web desktop, Wardrive and Deauth Flood. The radio does one at a time: whoever asks
 *        while one runs waits for it and gets the same networks.
 */
#pragma once

#include "wifi_scan_radio.h"

#include <condition_variable>
#include <mutex>

class SharedWifiScan {
public:
    SharedWifiScan(WifiScanRadio &radio, WifiScanClock &clock) : radio_(radio), clock_(clock) {}

    /* Any task but the UI thread: it blocks for the length of the scan. Without memory for the networks it has failed. */
    WifiScanEnd scan(std::vector<WifiNetwork> &found, const WifiScanHasToEnd &has_to_end);

private:
    WifiScanEnd run(std::vector<WifiNetwork> &found, const WifiScanHasToEnd &has_to_end);
    WifiScanEnd wait_for_the_other(std::unique_lock<std::mutex> &lock, std::vector<WifiNetwork> &found,
                                   const WifiScanHasToEnd &has_to_end);
    void hand_over(const std::vector<WifiNetwork> &found, WifiScanEnd end);

    WifiScanRadio &radio_;
    WifiScanClock &clock_;

    std::mutex mutex_;                      /* guards the fields below, never held while the radio scans */
    std::condition_variable changed_;
    bool is_running_ = false;
    unsigned scans_ended_ = 0;
    unsigned waiting_ = 0;                  /* for the scan that runs, or for a copy of the last result */
    WifiScanEnd last_end_ = WifiScanEnd::Failed;
    std::vector<WifiNetwork> last_found_;   /* only while somebody waits for it */
};

/* The watch's radio, or the simulator's. */
SharedWifiScan &shared_wifi_scan();
