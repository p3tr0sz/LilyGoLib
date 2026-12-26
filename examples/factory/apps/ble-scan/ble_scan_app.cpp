/**
 * @file  ble_scan_app.cpp
 * @brief Lists the Bluetooth Low Energy devices nearby, with their signal, and scans again and again while it is open.
 *
 * domain/ reads and sorts the devices, application/ scans, ui/ has a screen for the watch and one for other boards,
 * web/ is the scan of the desktop.
 */
#include "application/app_id.h"
#include "core/app/app_code.h"
#include "infrastructure/this_watch.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription ble_scan_app;

/* services/bluetooth/: Bluetooth is on from before create() until after the app is destroyed. */
extern const app_resource_t *const bluetooth_app_resources[];

#if defined(EXCLUDE_BLE_SCANNER)

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &context)
{
    using namespace ble_scan;
    AppInstance instance;
#if FACTORY_WATCH_UI
    instance.screen = create_watch_screen(
        { bluetooth_scanner(), saved_options(), milliseconds_since_start, context.memory, Letters::Latin });
#else
    instance.screen = create_board_screen(
        { bluetooth_scanner(), saved_options(), milliseconds_since_start, context.memory, Letters::Ascii });
#endif
    return instance;
}

LV_IMG_DECLARE(img_bluetooth);
static constexpr AppCode CODE = in_this_build(create, &img_bluetooth);

#endif

static constexpr auto BUFFERS = declared_buffers(ble_scan::HEARD_DEVICES, ble_scan::SHOWN_DEVICES);

constexpr AppDescription ble_scan_app = {
    ble_scan::APP_ID, "BLE Scanner",
    "List nearby Bluetooth Low Energy devices the watch can see.",
    AppCategory::Bluetooth, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available, bluetooth_app_resources,
    BUFFERS.data(), BUFFERS.size(),
};
