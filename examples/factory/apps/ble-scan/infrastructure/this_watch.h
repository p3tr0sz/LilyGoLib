/**
 * @file  this_watch.h
 * @brief What the scanner needs of the watch besides Bluetooth: a place for its options.
 */
#pragma once

#include "apps/ble-scan/application/scan_options_store.h"

namespace ble_scan {

/* In <flash>/config, with a copy on the card (hw_config.h). UI thread. */
const ScanOptionsStore &saved_options();

}   // namespace ble_scan
