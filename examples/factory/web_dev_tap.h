/**
 * @file  web_dev_tap.h
 * @brief What a finger does, for the test hooks: opens an app as a tap in the app list, closes it with the back
 *        swipe. Simulator and measuring builds (-D LILYGO_DISP_PERF) only. UI thread.
 */
#pragma once

#include "web_tools.h"

struct AppDescription;

#if FACTORY_WEB && (!defined(ARDUINO) || defined(LILYGO_DISP_PERF))
/* Wakes the screen. false while it still ignores taps, as it does for a moment after waking. */
bool web_dev_tap_ready(void);
/* The same from a request, up to a second long: the taps that follow count. */
void web_dev_tap_wait_until_ready(void);
/* Does nothing for an unknown name. */
void web_dev_tap_open(const char *app);
void web_dev_tap_open(const AppDescription &app);

/* Where the swipe starts: in the middle of the page, or on the title bar for a page whose content keeps
 * sideways drags for itself. */
enum class WebDevSwipe { kPage, kTitleBar };
void web_dev_swipe_back(WebDevSwipe from);
#endif
