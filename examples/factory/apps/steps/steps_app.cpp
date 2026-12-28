/**
 * @file  steps_app.cpp
 * @brief The steps of today and of the last seven days. It is services/steps/ that counts and keeps them, also while the app is
 *        closed; this is its screen. Only a watch that has the counter has it.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription steps_app;

#if FACTORY_WATCH_UI && FACTORY_HAS_BHI260

static AppInstance create(const AppContext &)
{
    return steps::create_screen(step_counter());
}

LV_IMG_DECLARE(img_watch_steps);
static constexpr AppCode CODE = in_this_build(create, &img_watch_steps);

#else

static constexpr AppCode CODE = LEFT_OUT;

#endif

constexpr AppDescription steps_app = {
    "steps", "Steps",
    "The steps of today and of the last seven days.",
    AppCategory::Sensors, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
