/**
 * @file  this_watch.h
 * @brief What the scanner needs of the watch besides Bluetooth: a clock, and a place for its options.
 */
#pragma once

#include "apps/ble-scanner/application/scan_options_store.h"

namespace ble_scanner {

/* From any task. Starts again at 0 after 49 days, and does not jump when the time of day is set. */
uint32_t milliseconds();

/* The options live on until the watch restarts. */
ScanOptionsStore &options_until_restart();

}   // namespace ble_scanner
