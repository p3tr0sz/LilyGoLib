/**
 * @file  ble_scan_app.cpp
 * @brief Lists the Bluetooth Low Energy devices nearby, with their signal, and scans again and again while it is open.
 *
 * domain/ reads and sorts the devices, application/ scans, ui/ has a screen for the watch and one for other boards,
 * web/ is the scan of the desktop.
 */
#include "application/app_id.h"
#include "core/app/app_description.h"
#include "infrastructure/this_watch.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>
#include <type_traits>

extern const AppDescription ble_scan_app;

/* services/bluetooth/: Bluetooth is on from before create() until after the app is destroyed. */
extern const app_resource_t *const bluetooth_app_resources[];

typedef AppInstance (*Create)(const AppContext &context);
typedef bool (*IsAvailable)();

#if defined(EXCLUDE_BLE_SCANNER)

/* Neither the code nor the picture gets into the build. */
static constexpr const void *ICON = nullptr;
static constexpr Create CREATE = nullptr;
static bool never() { return false; }
static constexpr IsAvailable IS_AVAILABLE = never;

#else

static AppInstance create(const AppContext &context)
{
    using namespace ble_scan;
    static_assert(std::is_trivially_copyable<FoundDevice>::value, "plain data only: it lies in memory of the shell");
    const ScannerMemory memory = { static_cast<FoundDevice *>(context.memory.buffer(0)),
                                   static_cast<FoundDevice *>(context.memory.buffer(1)) };
    AppInstance instance;
#if FACTORY_WATCH_UI
    instance.screen = create_watch_screen({ bluetooth_scanner(), saved_options(), milliseconds, memory, Letters::Latin });
#else
    instance.screen = create_board_screen({ bluetooth_scanner(), saved_options(), milliseconds, memory, Letters::Ascii });
#endif
    return instance;
}

LV_IMG_DECLARE(img_bluetooth);
static constexpr const void *ICON = &img_bluetooth;
static constexpr Create CREATE = create;
static constexpr IsAvailable IS_AVAILABLE = nullptr;

#endif

static constexpr AppBuffer BUFFERS[] = {
    { "device list", ble_scan::ScannerMemory::BYTES, MemoryKind::Large },
    { "device list copy", ble_scan::ScannerMemory::BYTES, MemoryKind::Large },
};

constexpr AppDescription ble_scan_app = {
    ble_scan::APP_ID, "BLE Scanner",
    "List nearby Bluetooth Low Energy devices the watch can see.",
    AppCategory::Bluetooth, ICON, CREATE, AppFrame::TitledPage, IS_AVAILABLE, bluetooth_app_resources,
    BUFFERS, sizeof(BUFFERS) / sizeof(BUFFERS[0]),
};
