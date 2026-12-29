/**
 * @file  qr_code_app.cpp
 * @brief Shows a QR code with something useful about the watch (its name and address, the Wi-Fi network,
 *        the position) or a web address; the boards without the watch UI can also
 *        type the text.
 *
 * domain/ writes the text, infrastructure/ asks the watch for what is in it, ui/ has the two screens.
 */
#include "core/app/app_code.h"
#include "infrastructure/this_watch.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription qr_code_app;

#if defined(EXCLUDE_QRCODE)

static constexpr AppCode CODE = LEFT_OUT;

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
static constexpr AppCode CODE = in_this_build(create, &img_qrcode);

#endif

constexpr AppDescription qr_code_app = {
    "qr-code", "QR Code",
    "Show a QR code with the watch's details, its Wi-Fi, its position or a web address.",
    AppCategory::Tools, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
