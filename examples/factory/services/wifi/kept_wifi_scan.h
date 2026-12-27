/**
 * @file  kept_wifi_scan.h
 * @brief The last Wi-Fi scan of a page of the web desktop: one at a time, which later requests join, and the networks
 *        of the last complete one, kept for whoever asks.
 */
#pragma once

#include "wifi_scan.h"

#include <mutex>
#include <optional>
#include <vector>

struct KeptWifiNetworks {
    bool is_scanning = false;
    std::optional<WifiScanEnd> outcome;     /* of the last scan that ended */
    long long ended_at = 0;                 /* the last complete scan, UTC seconds; 0: there was none yet */
    std::vector<WifiNetwork> networks;      /* the last complete scan's, the strongest first */
};

/* Any task. */
class KeptWifiScan {
public:
    /* false: one is running already. After a true the caller scans, and calls end() whatever happens. */
    bool begin();
    /* Also false when the last one, however it ended, ended less than `age_ms` ago. */
    bool begin_if_older(uint32_t now_ms, uint32_t age_ms);

    /* Without a complete scan the networks before it stay. Takes no memory. */
    void end(WifiScanEnd how, std::vector<WifiNetwork> &&found, long long utc_s, uint32_t now_ms);

    /* May throw std::bad_alloc. */
    KeptWifiNetworks result() const;

private:
    mutable std::mutex mutex_;              /* guards the fields below */
    KeptWifiNetworks result_;
    uint32_t last_end_ms_ = 0;
};

/* "complete", "stopped" or "failed"; nullptr: no scan has ended yet. */
const char *wifi_scan_outcome(const std::optional<WifiScanEnd> &outcome);
