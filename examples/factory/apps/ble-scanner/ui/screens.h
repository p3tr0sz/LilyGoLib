/**
 * @file  screens.h
 * @brief The two forms of the app's screen; the description picks the one for the board.
 */
#pragma once

#include "apps/ble-scanner/application/scanner.h"
#include "core/app/app_instance.h"

namespace ble_scanner {

std::unique_ptr<AppScreen> create_watch_screen(const ScannerParts &parts);  /* a list, with pages for the rest */
std::unique_ptr<AppScreen> create_board_screen(const ScannerParts &parts);  /* everything on one page */

}   // namespace ble_scanner
