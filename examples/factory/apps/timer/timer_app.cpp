/**
 * @file  timer_app.cpp
 * @brief Countdowns of lengths that a person picks, several at once. It is services/clock/ that counts, rings and keeps the recent
 *        lengths, also while the app is closed; this is their screen. Only the watch has it.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "services/clock/clock.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription timer_app;

#if defined(EXCLUDE_CLOCK_TOOLS) || !FACTORY_WATCH_UI

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &)
{
    return timer::create_screen(clock_service().countdowns);
}

LV_IMG_DECLARE(img_watch_timer);
static constexpr AppCode CODE = in_this_build(create, &img_watch_timer);

#endif

constexpr AppDescription timer_app = {
    "timer", "Timer",
    "Up to five countdowns at once, each with an alert.",
    AppCategory::Clock, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
