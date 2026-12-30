/**
 * @file  app_host_wiring.cpp
 * @brief See app_host_wiring.h.
 */
#include "app_host_wiring.h"

#include "dark_display_wiring.h"
#include "fido2_device.h"
#include "services/buttons/buttons.h"
#include "shell/app_host.h"
#include "ui_define.h"
#include "ui_resource_notice.h"
#include "ui_watch_shell.h"

#include <thread>

namespace {

#ifdef ARDUINO
TaskHandle_t s_ui_task = nullptr;
bool is_ui_thread() { return xTaskGetCurrentTaskHandle() == s_ui_task; }
#else
std::thread::id s_ui_thread;
bool is_ui_thread() { return std::this_thread::get_id() == s_ui_thread; }
#endif

void wear_accent_of(AppCategory category) { ui_app_accent_push(app_category_name(category)); }

#if FACTORY_WATCH_UI
bool is_dark() { return dark_display().is_dark(); }
void button_left_over(AppButton, ButtonPress press)
{
    if (press == ButtonPress::Click) watch_shell_button_clicked();
}
void launcher_shows() { watch_shell_show_under_app(); }
void launcher_returns() { watch_shell_on_app_exit(); }
void say_stopped(const char *app_name)
{
    watch_shell_show_face(false);
    ui_app_stopped_notice_show(app_name);
}
#else
bool is_dark() { return false; }
void button_left_over(AppButton, ButtonPress) {}
void launcher_shows() {}
void launcher_returns() {}
void say_stopped(const char *app_name) { ui_app_stopped_notice_show(app_name); }
#endif

WatchStage s_stage({ is_ui_thread, is_dark, fido2_device_waits_for_button, button_left_over, ui_screen_wipe_start, hw_crash_note_app, wear_accent_of,
                     ui_app_accent_pop, launcher_shows, launcher_returns, ui_resource_notice_show, say_stopped });
AppHost s_app_host(s_stage, app_heap(), app_catalog());

}   // namespace

void app_host_note_ui_thread()
{
#ifdef ARDUINO
    s_ui_task = xTaskGetCurrentTaskHandle();
#else
    s_ui_thread = std::this_thread::get_id();
#endif
}

void app_host_start(const LauncherScreen &screen)
{
    s_stage.start(screen);
    listen_to_buttons([](AppButton button, ButtonPress press) { s_app_host.note_button(button, press); });
}

void app_host_pass_buttons_on() { s_app_host.pass_buttons_on(); }

AppHost &ui_app_host() { return s_app_host; }

bool ui_launch_app(const AppDescription &app) { return s_app_host.open(app); }

void menu_show() { s_app_host.close_old_app(); }
