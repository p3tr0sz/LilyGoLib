/**
 * @file  power_app.cpp
 * @brief Switches the watch off, restarts it or lets it sleep, each after a hold. Whether something runs that would be cut off,
 *        and what is shown and saved before the end, is not decided here but by the shell, for the power menu too
 *        (shell/leaving_watch.h).
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription power_app;

static AppInstance create(const AppContext &)
{
#if FACTORY_WATCH_UI
    return power::create_watch_screen(power_switch(), watch_leaver());
#else
    return power::create_board_screen(power_switch(), watch_leaver());
#endif
}

LV_IMG_DECLARE(img_power);
static constexpr AppCode CODE = in_this_build(create, &img_power);

constexpr AppDescription power_app = {
    "power", "Power",
    "Power off, sleep or restart the watch.",
    AppCategory::System, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
