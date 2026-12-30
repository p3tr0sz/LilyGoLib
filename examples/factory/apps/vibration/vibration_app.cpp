/**
 * @file  vibration_app.cpp
 * @brief A person chooses how a tap feels, one of the motor's effects, and tries it. services/haptics/ keeps the choice.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/vibration_screen.h"

#include <lvgl.h>

extern const AppDescription vibration_app;

#if defined(EXCLUDE_DRV2605)

static constexpr AppCode CODE = LEFT_OUT;

#else

/* Only the watch UI has the switch in Settings. */
static constexpr const char *NOTE = FACTORY_WATCH_UI ? "Taps use this effect. Settings > Vibration turns them off."
                                                     : "Taps use this effect.";

static AppInstance create(const AppContext &)
{
    AppInstance instance;
    instance.screen = vibration::create_vibration_screen(haptics(), NOTE);
    return instance;
}

LV_IMG_DECLARE(img_tools);
static constexpr AppCode CODE = in_this_build(create, &img_tools, board_has_vibration_motor);

#endif

constexpr AppDescription vibration_app = {
    "vibration", "Vibration",
    "Choose how a tap feels.",
    AppCategory::Hardware, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
