/**
 * @file  scan_end.h
 * @brief What it means when NimBLE says that a scan is over.
 *
 * NimBLE gives a reason, but 0 stands for two things: the time was up, or the chip was reset in the middle. On a reset it
 * first marks itself as out of sync with the chip and then ends the scan, in ble_hs_reset(), so that tells the two apart.
 * BLE_HS_EPREEMPTED stands for two things as well: NimBLE needed the chip for work of its own, or it is being shut down.
 */
#pragma once

#include "bluetooth_scan.h"

/* NimBLE's, at the moment it reports the end. */
enum class HostState : uint8_t {
    Working,
    Resetting,      /* out of sync with the chip, until it has started it again */
    Stopping,       /* or stopped: Bluetooth is off, or will be in a moment */
};

/* On NimBLE's host task: takes no memory and no lock. */
ScanEnd scan_end(int reason, HostState host) noexcept;
