/**
 * @file  scan_options_text.h
 * @brief The options as the text of their file: {"active":true,"named_only":true,"auto_refresh":true,"every_s":30}.
 *
 * A person can edit the file on the card, and newer firmware can have written it. So each option is read by itself: one
 * that is missing or has a value this firmware does not know has its default, and what else is there does not matter.
 */
#pragma once

#include "apps/ble-scan/domain/scan_plan.h"

#include <string>
#include <string_view>

namespace ble_scan {

ScanOptions read_scan_options(std::string_view text);       /* any bytes at all; takes no memory */
std::string write_scan_options(const ScanOptions &options); /* may throw std::bad_alloc */

}   // namespace ble_scan
