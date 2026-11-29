/**
 * @file  wifi_runner.h
 * @brief The parts the Wi-Fi gate runs (wifi_resource.cpp), up in this order and down in reverse:
 *
 *   wifi_radio      up: nothing, the radio starts when something uses it; down: driver off
 *   wifi_rejoin     up: rejoin the newest saved network (station_rejoin.h); down: remember
 *                   whether the station was on a network, for the next up
 *   wifi_web_link   up: web_server_link_up(); down: web_server_link_down()
 *
 * Down in reverse means the link (and the access point) goes while the radio still runs, and the
 * rejoin reads the station before the radio goes off. Each platform defines them:
 * wifi_resource_esp.cpp on the watch, wifi_resource_sim.cpp in the simulator.
 */
#pragma once

#include "../app_resource.h"

extern const app_resource_t wifi_radio;
extern const app_resource_t wifi_rejoin;
extern const app_resource_t wifi_web_link;
