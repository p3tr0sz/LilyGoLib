/**
 * @file  background_scans.h
 * @brief The Wi-Fi and Bluetooth scans nobody on the watch waits for: those of the web desktop, Sentinel and Wardrive.
 *        They share the radios with the open app, so an app can pause them.
 *
 * Whoever scans in the background, on its own task:
 *
 *   const BackgroundScan scan;
 *   if (!scan) return false;                                   // paused
 *   while (is_scanning() && !scan.is_broken_off()) sleep();    // look at least every 100 ms
 */
#pragma once

#include "core/lifecycle/pausable_work.h"

/* On the stack of the task that scans, for as long as it uses the radio. */
class BackgroundScan {
public:
    BackgroundScan();

    explicit operator bool() const { return static_cast<bool>(run_); }
    /* The scan has to end now; what it found so far does not count. */
    bool is_broken_off() const { return run_.is_broken_off(); }

private:
    PausableWork::Run run_;
};

/* On the watch only, for a Wi-Fi scan that was broken off. The driver reports its end as for any other scan. */
void wifi_driver_scan_stop(void);

/* UI thread. No scan runs once this returns true, and none starts until they are resumed. false: one did not end within
 * half a second; nothing is paused then. Gives the board lock back while it waits. */
bool background_scans_pause(void);
void background_scans_resume(void);

/* Any task. To say so instead of starting a scan; it may change right after. */
bool background_scans_are_paused(void);
