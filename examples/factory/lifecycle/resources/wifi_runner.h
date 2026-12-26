/**
 * @file  wifi_runner.h
 * @brief The parts the Wi-Fi gate runs (wifi_resource.cpp), up in this order and down in reverse:
 *
 *   wifi_radio      up: nothing, the radio starts when something uses it; down: driver off
 *   wifi_rejoin     up: rejoin the newest saved network (station_rejoin.h); down: remember
 *                   whether the station was on a network, for the next up
 *   wifi_web_link   up: web_server_link_up(); down: web_server_link_down()
 *   wifi_pause_notice  up: logs that Wi-Fi is back after a pause; down, when a hush stops it:
 *                   tells the web desktop (system.wifi.pausing) and logs it
 *
 * Down in reverse means the desktop hears of a pause while its link is still up, the link (and
 * the access point) goes while the radio still runs, and the rejoin reads the station before the
 * radio goes off. Each platform defines the first three: wifi_resource_esp.cpp on the watch,
 * wifi_resource_sim.cpp in the simulator; the notice is shared (wifi_pause_notice.cpp).
 *
 * Down cannot fail, so whoever hushes the gate takes web_requests_ended first (also per platform): refused while the
 * server is in a request that does not end in time or must not be cut, with the link still up (web_requests.h).
 */
#pragma once

#include "../app_resource.h"

extern const app_resource_t wifi_radio;
extern const app_resource_t wifi_rejoin;
extern const app_resource_t wifi_web_link;
extern const app_resource_t wifi_pause_notice;
extern const app_resource_t web_requests_ended;
