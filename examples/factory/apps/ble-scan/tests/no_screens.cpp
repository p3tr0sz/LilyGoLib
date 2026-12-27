#if defined(LIFECYCLE_HOST_TEST) && !defined(LVGL_HOST_TEST)
/* What ble_scan_app.cpp links to, empty: the tests read its description and never open it. The real ones
 * need LVGL and the hardware layer. */
#include "apps/ble-scan/application/scanner.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

BluetoothScanner &bluetooth_scanner()
{
    abort();
}

namespace ble_scan {

const ScanOptionsStore &saved_options()
{
    abort();
}

AppInstance create_watch_screen(const ScannerParts &)
{
    return {};
}

AppInstance create_board_screen(const ScannerParts &)
{
    return {};
}

}   // namespace ble_scan
#endif
