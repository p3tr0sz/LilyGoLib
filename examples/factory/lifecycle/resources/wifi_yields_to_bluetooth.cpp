/**
 * @file  wifi_yields_to_bluetooth.cpp
 * @brief The split coexistence policy's watch-app half (wifi_resource.h): while a Bluetooth watch
 *        app is open, Wi-Fi yields to it. Three parts, in a chain:
 *
 *   wifi_tools_stopped        refused while a web Wi-Fi tool holds the radio (tools_wifi_claim),
 *                             "Stop Wi-Fi Sniffer first.": its capture or access point would be
 *                             cut off under it
 *   web_requests_ended        refused while the web server is in a request that does not end, or
 *                             writes a firmware update; otherwise it is idle (wifi_runner.h)
 *   wifi_hushed_by_bluetooth  hushes the Wi-Fi gate in Bluetooth's name: the desktop is told
 *                             (wifi_pause_notice), its link goes down, the radio goes off, so the
 *                             Bluetooth controller starts with Wi-Fi's internal RAM free; back
 *                             when the app closes
 *
 * The web desktop's own BLE tools don't take it (bluetooth_web_tool_resources): they need both
 * radios, and with the link down their requests could not reach the watch. UI thread.
 */
#include "wifi_resource.h"
#include "wifi_runner.h"

#include "../resource_chain.h"
#include "../stop_first.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_tools.h"       /* tools_wifi_owner */
#endif

#include <stddef.h>

/* The web Wi-Fi tool holding the radio ("Wi-Fi Sniffer"), or NULL. */
static const char *wifi_tool_holder(void)
{
#if FACTORY_WEB
    return tools_wifi_owner();
#else
    return NULL;
#endif
}

static const stop_first_t s_wifi_tools = { wifi_tool_holder };
static const app_resource_t wifi_tools_stopped = { "Wi-Fi tools", stop_first_acquire, stop_first_release,
                                                   (void *)&s_wifi_tools };
static const app_resource_t wifi_hushed_by_bluetooth = { "Bluetooth", resource_gate_hush_acquire,
                                                         resource_gate_hush_release, &wifi_gate };

static const app_resource_t *const s_parts[] = { &wifi_tools_stopped, &web_requests_ended, &wifi_hushed_by_bluetooth, NULL };

const app_resource_t wifi_yields_to_bluetooth = { "Wi-Fi", resource_chain_acquire, resource_chain_release,
                                                  (void *)s_parts };
