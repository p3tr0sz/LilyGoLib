/**
 * @file  wifi_resource.h
 * @brief The Wi-Fi gate (lifecycle/resource_gate.h): Wi-Fi runs while boot and the web desktop
 *        want it and nothing hushes it. Its runner is the radio, the rejoin of the newest saved
 *        network and the web desktop's network link (wifi_runner.h).
 *
 * Nothing hushes it yet; the Bluetooth coexistence policy will, with a hush resource on
 * wifi_gate. Until then boot's want, taken where boot has always rejoined, keeps it running for
 * good, so Wi-Fi behaves exactly as it did before the gate. UI thread.
 */
#pragma once

#include "../resource_gate.h"

extern resource_gate_t wifi_gate;

/* Boot's soft want, never given back: taken in setup() right after setupGui(), where the saved
 * network has always been rejoined, and that is what it does now. Taking it again does nothing. */
void wifi_want_from_boot(void);

/* The web desktop's soft want, held from web_server_start() to web_server_stop(). */
void wifi_want_for_web_desktop(void);
void wifi_unwant_for_web_desktop(void);
