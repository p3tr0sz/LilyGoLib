/**
 * @file  qr_code_app.cpp
 * @brief Shows a QR code with something useful about the watch (its name and address, the Wi-Fi network,
 *        the position) or a web address; the boards without the watch UI can also
 *        type the text.
 *
 * domain/ writes the text, infrastructure/ asks the watch for what is in it, ui/ has the two screens.
 */
#include "core/app/app_description.h"
#include "infrastructure/this_watch.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription qr_code_app;

typedef AppInstance (*Create)(const AppContext &context);
typedef bool (*IsAvailable)();

#if defined(EXCLUDE_QRCODE)

/* Neither the code nor the picture gets into the build. */
static constexpr const void *ICON = nullptr;
static constexpr Create CREATE = nullptr;
static bool never() { return false; }
static constexpr IsAvailable IS_AVAILABLE = never;

#else

static AppInstance create(const AppContext &)
{
    using namespace qr_code;
    AppInstance instance;
#if FACTORY_WATCH_UI
    instance.screen = create_picker_screen(this_watch());
#else
    instance.screen = create_editor_screen(this_watch());
#endif
    return instance;
}

LV_IMG_DECLARE(img_qrcode);
static constexpr const void *ICON = &img_qrcode;
static constexpr Create CREATE = create;
static constexpr IsAvailable IS_AVAILABLE = nullptr;

#endif

constexpr AppDescription qr_code_app = {
    "qr-code", "QR Code",
    "Generate a QR code from text you enter.",
    AppCategory::Tools, ICON, CREATE, AppFrame::TitledPage, IS_AVAILABLE,
};
