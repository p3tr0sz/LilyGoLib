/**
 * @file  wifi_yields_to_bluetooth.cpp
 * @brief The split coexistence policy's watch-app half (wifi_resource.h): while a Bluetooth watch
 *        app is open, Wi-Fi yields to it. The steps are those of every pause of Wi-Fi (wifi_pause.h):
 *        the desktop is told, its requests end, its link goes down and the radio goes off, so the
 *        Bluetooth controller starts with Wi-Fi's internal RAM free. Back when the app closes.
 *
 * The web desktop's own BLE tools don't take it (bluetooth_web_tool_resources): they need both
 * radios, and with the link down their requests could not reach the watch. UI thread.
 */
#include "wifi_resource.h"

#include "services/web_desktop/pause_messages.h"
#include "wifi_pause.h"
#include "core/lifecycle/announced_pause.h"

static constexpr AnnouncedPause s_pause(&wifi_gate, "Bluetooth", &wifi_may_pause, tell_desktop_wifi_pauses,
                                        &wifi_web_link_dropped);

const app_resource_t wifi_yields_to_bluetooth = s_pause.as_resource("Wi-Fi");
