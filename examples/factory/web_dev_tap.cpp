/**
 * @file  web_dev_tap.cpp
 * @brief What a finger does, for the test hooks (web_dev_tap.h).
 */
#include "web_dev_tap.h"

#if FACTORY_WEB && (!defined(ARDUINO) || defined(LILYGO_DISP_PERF))

#include "shell/app_catalog.h"
#include "ui_define.h"
#include "ui_watch_shell.h"

#include <chrono>
#include <memory>
#include <thread>

void web_screen_perf_swipe(int16_t x, int16_t y, int16_t x2, int16_t y2);    /* web_screen.cpp */

bool web_dev_tap_ready(void)
{
#if FACTORY_WATCH_UI
    watch_shell_wake();
    return !watch_shell_input_guard_active();
#else
    return true;
#endif
}

void web_dev_tap_wait_until_ready(void)
{
    for (int i = 0; i < 40; i++) {
        auto ready = std::make_shared<bool>(false);         /* a job that runs late still has it */
        web_ui_run([ready] { *ready = web_dev_tap_ready(); });
        if (*ready) return;
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
}

void web_dev_tap_open(const AppDescription &app)
{
#if FACTORY_WATCH_UI
    watch_shell_launch(app, WATCH_VIEW_FACE);
#else
    ui_launch_app(app);
#endif
}

void web_dev_tap_open(const char *app)
{
    const AppDescription *entry = app_catalog_find(app);
    if (entry) web_dev_tap_open(*entry);
}

void web_dev_swipe_back(WebDevSwipe from)
{
    lv_display_t *display = lv_display_get_default();
    const int32_t w = lv_display_get_horizontal_resolution(display);
    const int32_t h = lv_display_get_vertical_resolution(display);
    const int16_t y = (int16_t)(from == WebDevSwipe::kPage ? h * 54 / 100 : h * 6 / 100);
    web_screen_perf_swipe((int16_t)(w * 8 / 100), y, (int16_t)(w * 94 / 100), y);
}

#endif
