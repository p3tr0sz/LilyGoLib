#if defined(LIFECYCLE_HOST_TEST) && !defined(LVGL_HOST_TEST)
/* What ble_scanner_app.cpp links to, empty: the tests read its description and never open it. The real ones
 * need LVGL and the hardware layer. */
#include "apps/ble-scanner/application/scanner.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

BluetoothScanner &bluetooth_scanner()
{
    abort();
}

namespace ble_scanner {

uint32_t milliseconds()
{
    return 0;
}

ScanOptionsStore &options_until_restart()
{
    abort();
}

std::unique_ptr<AppScreen> create_watch_screen(const ScannerParts &)
{
    return nullptr;
}

std::unique_ptr<AppScreen> create_board_screen(const ScannerParts &)
{
    return nullptr;
}

}   // namespace ble_scanner
#endif
