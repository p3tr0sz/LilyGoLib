/**
 * @file  alarm_app.cpp
 * @brief Up to four alarms, and the one that is snoozed. It is services/clock/ that keeps them and shell/ring_page.* that
 *        rings, also while the app is closed; these are the pages to set them. Only the watch has it.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription alarm_app;

#if defined(EXCLUDE_CLOCK_TOOLS) || !FACTORY_WATCH_UI

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &)
{
    return alarms::create_screen(alarms::AlarmEditing(clock_service().alarms, time_of_day_now));
}

LV_IMG_DECLARE(img_clock);
static constexpr AppCode CODE = in_this_build(create, &img_clock);

#endif

constexpr AppDescription alarm_app = {
    "alarm", "Alarm",
    "Set alarms that wake the watch at a chosen time.",
    AppCategory::Clock, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};
