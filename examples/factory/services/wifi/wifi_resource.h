/**
 * @file  wifi_resource.h
 * @brief The Wi-Fi gate (core/lifecycle/resource_gate.h): Wi-Fi runs while the user's Wi-Fi switch
 *        or the web desktop wants it, or a Wi-Fi app requires it, and nothing hushes it. Its
 *        runner is the radio, the rejoin of the newest saved network and a want for the web desktop's
 *        network link (wifi_runner.h).
 *
 * With nothing wanting it the radio is off, which gives its internal RAM back. A hush stops it
 * while held: the Bluetooth coexistence policy's, while a Bluetooth watch app is open
 * (wifi_yields_to_bluetooth), or that of an app that asks for it (service_pauses.h). UI thread.
 */
#pragma once

#include "core/lifecycle/resource_gate.h"

extern resource_gate_t wifi_gate;

/* A requirement on the gate: Wi-Fi runs while an app holds it (it is started if it stopped) and nothing
 * pauses it meanwhile. */
extern const app_resource_t wifi_required;

/* The list a Wi-Fi watch app puts in AppDescription::resources (the Wi-Fi tools, Wardrive, the Wi-Fi Security apps). */
extern const app_resource_t *const wifi_app_resources[];

/* The list of WiFi and WiFi Analyzer, which scan with the driver itself: it runs one scan at a time and keeps one result,
 * and a scan for the web desktop would take theirs away. Not for an app that scans through services/background_scans/,
 * as Wardrive does: it would pause itself. wifi_list_app_resources.cpp. */
extern const app_resource_t *const wifi_list_app_resources[];

/* The list of Net Radio: Wi-Fi and the speaker (watch_parts.h). net_radio_resources.cpp. */
extern const app_resource_t *const net_radio_app_resources[];

/* The split coexistence policy's watch-app half, the first part of bluetooth_resource: refused
 * while a web Wi-Fi tool holds the radio ("Stop Wi-Fi Sniffer first."), otherwise Wi-Fi pauses
 * (the gate is hushed in Bluetooth's name) until it is given back. wifi_yields_to_bluetooth.cpp. */
extern const app_resource_t wifi_yields_to_bluetooth;

/* The user's Wi-Fi switch (the quick-settings tile, the WiFi app's own switch), saved for the
 * next boot (wifi_switch.cpp): while on it wants Wi-Fi; off gives back only its own want, so Wi-Fi
 * stops once nothing else wants it — the web desktop keeps it while it runs, a Wi-Fi app while it
 * is open. The station rejoins a saved network only while the switch is on. Joining or leaving a
 * network stays with the caller (hw_wifi_autoconnect, hw_set_wifi_connect, hw_wifi_disconnect).
 * wifi_switch_restore() runs in setup() right after setupGui(), where boot has always rejoined:
 * on unless saved off. */
void wifi_switch_restore(void);
void wifi_switch_turn_on(void);
void wifi_switch_turn_off(void);
bool wifi_switch_is_on(void);

/* Main loop: rejoins the saved network when the station dropped off it while it should be on
 * (light sleep with the screen off, the router letting go). Does nothing in the simulator. */
void wifi_station_keep(uint32_t now_ms);

/* Main loop: starts Wi-Fi or the web desktop's link again when it is wanted but did not start, for example after a
 * Bluetooth app that left little memory. */
void wifi_retry(uint32_t now_ms);

/* The web desktop's soft want, held from web_server_start() to web_server_stop(). */
void wifi_want_for_web_desktop(void);
void wifi_unwant_for_web_desktop(void);
