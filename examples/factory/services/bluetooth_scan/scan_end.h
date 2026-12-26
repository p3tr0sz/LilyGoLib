/**
 * @file  scan_end.h
 * @brief What it means when NimBLE says that a scan is over.
 *
 * NimBLE gives a reason, but 0 stands for two things: the time was up, or the chip was reset in the middle. On a reset it
 * first marks itself as out of sync with the chip and then ends the scan, in ble_hs_reset(), so that tells the two apart.
 */
#pragma once

#include "bluetooth_scan.h"

enum class ChipSync : uint8_t { InSync, Lost };     /* while the end is reported: ble_hs_synced() */

/* On NimBLE's host task: takes no memory and no lock. */
ScanEnd scan_end(int reason, ChipSync sync) noexcept;
