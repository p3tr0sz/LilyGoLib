/**
 * @file  help_app.cpp
 * @brief What every app of this watch does, from their own descriptions, so nothing is written twice and it works without an SD card.
 *        The "?" of the web desktop has words of its own (web/help.txt).
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/help_screen.h"

#include <lvgl.h>

extern const AppDescription help_app;

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &context)
{
    AppInstance instance;
    instance.screen = help::create_help_screen(context.installed);
    return instance;
}

LV_IMG_DECLARE(img_tools);
static constexpr AppCode CODE = in_this_build(create, &img_tools);

#endif

constexpr AppDescription help_app = {
    "help", "Help",
    "What each app does — this screen.",
    AppCategory::System, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
