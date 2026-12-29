/**
 * @file  clock_apps.cpp
 * @brief The clock app of the boards without the watch's screens, which is not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_clock);

extern const AppDescription clock_tools_app;

#if defined(EXCLUDE_CLOCK_TOOLS) || FACTORY_WATCH_UI
static constexpr OldAppCode clock_tools_code = LEFT_OUT;
#else
extern app_t ui_clock_tools_main;
static constexpr OldAppCode clock_tools_code = built_in<ui_clock_tools_main>();
#endif
constexpr AppDescription clock_tools_app = old_app(
    "clock-tools", "Clock Tools",
    "Set the date, time and time zone, or get the time over Wi-Fi.",
    AppCategory::Clock, &img_clock, clock_tools_code);
