/**
 * @file  clock_apps.cpp
 * @brief Clock apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_watch_timer);
LV_IMG_DECLARE(img_clock);

extern const AppDescription timer_app,
    alarm_app,
    clock_tools_app;

#if defined(EXCLUDE_CLOCK_TOOLS) || !FACTORY_WATCH_UI
static constexpr OldAppCode timer_code = LEFT_OUT;
#else
extern app_t ui_timer_main;
static constexpr OldAppCode timer_code = built_in<ui_timer_main>();
#endif
constexpr AppDescription timer_app = old_app(
    "timer", "Timer",
    "A countdown timer with an alert when it ends.",
    AppCategory::Clock, &img_watch_timer, timer_code);

#if defined(EXCLUDE_CLOCK_TOOLS) || !FACTORY_WATCH_UI
static constexpr OldAppCode alarm_code = LEFT_OUT;
#else
extern app_t ui_alarm_main;
static constexpr OldAppCode alarm_code = built_in<ui_alarm_main>();
#endif
constexpr AppDescription alarm_app = old_app(
    "alarm", "Alarm",
    "Set alarms that wake the watch at a chosen time.",
    AppCategory::Clock, &img_clock, alarm_code);

#if defined(EXCLUDE_CLOCK_TOOLS) || FACTORY_WATCH_UI
static constexpr OldAppCode clock_tools_code = LEFT_OUT;
#else
extern app_t ui_clock_tools_main;
static constexpr OldAppCode clock_tools_code = built_in<ui_clock_tools_main>();
#endif
constexpr AppDescription clock_tools_app = old_app(
    "clock-tools", "Clock Tools",
    "Stopwatch, timer and alarm in one place.",
    AppCategory::Clock, &img_clock, clock_tools_code);
