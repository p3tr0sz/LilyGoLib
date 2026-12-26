/**
 * @file  this_watch.h
 * @brief What the scanner needs of the watch besides Bluetooth: a clock, and a place for its options.
 */
#pragma once

#include "apps/ble-scan/application/scan_options_store.h"

namespace ble_scan {

/* From any task. Starts again at 0 after 49 days, and does not jump when the time of day is set. */
uint32_t milliseconds();

/* In <flash>/config, with a copy on the card (hw_config.h). UI thread. */
ScanOptionsStore &saved_options();

}   // namespace ble_scan
