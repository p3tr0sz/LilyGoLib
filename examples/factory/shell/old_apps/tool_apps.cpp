/**
 * @file  tool_apps.cpp
 * @brief Tools of the watch itself that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_configuration);
LV_IMG_DECLARE(img_monitoring);
LV_IMG_DECLARE(img_power);
LV_IMG_DECLARE(img_tools);
LV_IMG_DECLARE(img_qrcode);

extern const AppDescription settings_app,
    monitor_app,
    power_app,
    terminal_app,
    scripts_app,
    automation_app,
    authenticator_app,
    help_app,
    qr_code_app;

extern app_t ui_sys_main;
static constexpr OldAppCode settings_code = built_in<ui_sys_main>();
constexpr AppDescription settings_app = old_app(
    "settings", "Settings",
    "Time, theme, Wi-Fi, brightness and the web-desktop PIN.",
    AppCategory::Tools, &img_configuration, settings_code);

extern app_t ui_monitor_main;
static constexpr OldAppCode monitor_code = built_in<ui_monitor_main>();
constexpr AppDescription monitor_app = old_app(
    "monitor", "Monitor",
    "Live battery, memory, CPU and uptime, with the log stream.",
    AppCategory::Tools, &img_monitoring, monitor_code);

extern app_t ui_power_main;
static constexpr OldAppCode power_code = built_in<ui_power_main>();
constexpr AppDescription power_app = old_app(
    "power", "Power",
    "Battery charge, voltage and power-management details.",
    AppCategory::Tools, &img_power, power_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode terminal_code = LEFT_OUT;
#else
extern app_t ui_terminal_main;
static constexpr OldAppCode terminal_code = built_in<ui_terminal_main>();
#endif
constexpr AppDescription terminal_app = old_app(
    "terminal", "Terminal",
    "A command console for the watch; the same shell as the web Terminal.",
    AppCategory::Tools, &img_tools, terminal_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode scripts_code = LEFT_OUT;
#else
extern app_t ui_script_main;
static constexpr OldAppCode scripts_code = built_in<ui_script_main>();
#endif
constexpr AppDescription scripts_app = old_app(
    "scripts", "Scripts",
    "Edit and run small sh-like .scr scripts on the watch.",
    AppCategory::Tools, &img_tools, scripts_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode automation_code = LEFT_OUT;
#else
extern app_t ui_automation_main;
static constexpr OldAppCode automation_code = built_in<ui_automation_main>();
#endif
constexpr AppDescription automation_app = old_app(
    "automation", "Automation",
    "Build trigger-condition-action rules that run with nothing connected.",
    AppCategory::Tools, &img_tools, automation_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode authenticator_code = LEFT_OUT;
#else
extern app_t ui_totp_main;
static constexpr OldAppCode authenticator_code = built_in<ui_totp_main>();
#endif
constexpr AppDescription authenticator_app = old_app(
    "authenticator", "Authenticator",
    "RFC 6238 two-factor codes. Secrets stay on the watch.",
    AppCategory::Tools, &img_configuration, authenticator_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode help_code = LEFT_OUT;
#else
extern app_t ui_help_main;
static constexpr OldAppCode help_code = built_in<ui_help_main>();
#endif
constexpr AppDescription help_app = old_app(
    "help", "Help",
    "What each app does — this screen.",
    AppCategory::Tools, &img_tools, help_code);

#if defined(EXCLUDE_QRCODE)
static constexpr OldAppCode qr_code_code = LEFT_OUT;
#else
extern app_t ui_qrcode_main;
static constexpr OldAppCode qr_code_code = built_in<ui_qrcode_main>();
#endif
constexpr AppDescription qr_code_app = old_app(
    "qr-code", "QR Code",
    "Generate a QR code from text you enter.",
    AppCategory::Tools, &img_qrcode, qr_code_code);
