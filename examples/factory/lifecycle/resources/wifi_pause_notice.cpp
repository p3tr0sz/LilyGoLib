/**
 * @file  wifi_pause_notice.cpp
 * @brief The Wi-Fi runner's last part (wifi_runner.h), so the first one down: when a hush stops
 *        the runner it tells the web desktop why, system.wifi.pausing {by, app}, while the link
 *        is still up, and logs it; when the runner is back after that pause it logs that too.
 *        Wi-Fi stopping because nobody wants it is no pause: nothing is said.
 *
 *   wifi: paused for 'BLE Scanner' (Bluetooth)
 *   wifi: back after 'BLE Scanner'
 */
#include "wifi_runner.h"
#include "wifi_resource.h"

#include "../lifecycle_log.h"
#include "../open_app_lease.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_internal.h"     /* web_json_str */
#include "../../web_server.h"       /* web_events_publish */
#endif

#include <stdio.h>
#include <string>

static char s_paused_for[32];      /* who the last pause was for, until the runner is back */

static void tell_the_desktop(const char *by, const char *app)
{
#if FACTORY_WEB
    std::string d = "{\"by\":";
    web_json_str(d, by);
    d += ",\"app\":";
    web_json_str(d, app);
    d += "}";
    web_events_publish("system.wifi.pausing", d.c_str());
#else
    (void)by;
    (void)app;
#endif
}

static bool back_after_pause(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    (void)error;
    if (!s_paused_for[0]) return true;
    char line[80];
    snprintf(line, sizeof(line), "wifi: back after '%s'", s_paused_for);
    lifecycle_log(line);
    s_paused_for[0] = '\0';
    return true;
}

static void pausing(const app_resource_t *self)
{
    (void)self;
    const char *by = resource_gate_hushed_by(&wifi_gate);
    if (!by) return;
    const char *app = open_app_lease_app();
    snprintf(s_paused_for, sizeof(s_paused_for), "%s", app[0] ? app : by);
    char line[96];
    snprintf(line, sizeof(line), "wifi: paused for '%s' (%s)", s_paused_for, by);
    lifecycle_log(line);
    tell_the_desktop(by, app);
}

const app_resource_t wifi_pause_notice = { "Wi-Fi pause notice", back_after_pause, pausing, NULL };
