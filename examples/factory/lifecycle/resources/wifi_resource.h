/**
 * @file  wifi_resource.h
 * @brief The Wi-Fi gate (lifecycle/resource_gate.h): Wi-Fi runs while boot and the web desktop
 *        want it and nothing hushes it. Its runner is the radio, the rejoin of the newest saved
 *        network and the web desktop's network link (wifi_runner.h).
 *
 * Boot's want, taken where boot has always rejoined, keeps it wanted for good; what stops it is
 * a hush: the Bluetooth coexistence policy's, while a Bluetooth watch app is open
 * (wifi_yields_to_bluetooth). UI thread.
 */
#pragma once

#include "../resource_gate.h"

extern resource_gate_t wifi_gate;

/* The split coexistence policy's watch-app half, the first part of bluetooth_resource: refused
 * while a web Wi-Fi tool holds the radio ("Stop Wi-Fi Sniffer first."), otherwise Wi-Fi pauses
 * (the gate is hushed in Bluetooth's name) until it is given back. wifi_yields_to_bluetooth.cpp. */
extern const app_resource_t wifi_yields_to_bluetooth;

/* Boot's soft want, never given back: taken in setup() right after setupGui(), where the saved
 * network has always been rejoined, and that is what it does now. Taking it again does nothing. */
void wifi_want_from_boot(void);

/* The web desktop's soft want, held from web_server_start() to web_server_stop(). */
void wifi_want_for_web_desktop(void);
void wifi_unwant_for_web_desktop(void);
