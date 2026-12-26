/**
 * @file  wifi_runner.h
 * @brief The parts the Wi-Fi gate runs (wifi_resource.cpp), up in this order and down in reverse:
 *
 *   wifi_radio      up: nothing, the radio starts when something uses it; down: driver off
 *   wifi_rejoin     up: rejoin the newest saved network (station_rejoin.h); down: remember
 *                   whether the station was on a network, for the next up
 *   the web link    wanted while Wi-Fi runs (web_link_gate.h)
 *   the log         a pause and its end (pause_log.h)
 *
 * Down in reverse means the link (and the access point) goes while the radio still runs, and the
 * rejoin reads the station before the radio goes off. Each platform defines the first two:
 * wifi_resource_esp.cpp on the watch, wifi_resource_sim.cpp in the simulator.
 *
 * Down cannot fail, so whoever hushes the gate asks first and ends the requests of the desktop
 * (wifi_pause.h).
 */
#pragma once

#include "core/lifecycle/app_resource.h"

extern const app_resource_t wifi_radio;
extern const app_resource_t wifi_rejoin;

/* Whether the link of the web desktop really goes down with Wi-Fi: yes on the watch. In the simulator it stays, so that
 * the tests can look at a pause; there only an app that pauses the desktop itself takes it down. */
bool web_link_goes_with_wifi(void);
