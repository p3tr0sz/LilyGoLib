/**
 * @file  options_file.h
 * @brief The file with the options of the scanner on the watch.
 */
#pragma once

#include "apps/ble-scan/application/scan_options_store.h"

namespace ble_scan {

/* In <flash>/config, with a copy on the card (hw_config.h). UI thread. */
const ScanOptionsStore &saved_options();

}   // namespace ble_scan
