/**
 * @file  stopwatch_app.cpp
 * @brief A stopwatch with lap times. It is services/clock/ that counts and keeps the laps, also while the app is closed;
 *        this is its screen. Only the watch has it.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription stopwatch_app;

#if defined(EXCLUDE_CLOCK_TOOLS) || !FACTORY_WATCH_UI

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &)
{
    return stopwatch::create_screen(clock_service().stopwatch, haptics());
}

LV_IMG_DECLARE(img_watch_stopwatch);
static constexpr AppCode CODE = in_this_build(create, &img_watch_stopwatch);

#endif

constexpr AppDescription stopwatch_app = {
    "stopwatch", "Stopwatch",
    "A stopwatch with lap times.",
    AppCategory::Clock, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
