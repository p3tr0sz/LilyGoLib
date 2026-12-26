/**
 * @file  firmware_stubs.h
 * @brief What wifi_resource_esp.cpp and web_link_gate.cpp take from hal_interface.h, web_server.h and
 *        web_requests.h. run_wifi_station_host_test.sh puts it in the place of these three.
 */
#pragma once

#include "core/lifecycle/app_resource.h"

#define FACTORY_WEB 1

void hw_wifi_autoconnect(void);
bool hw_wifi_station_wanted(void);
bool web_server_link_up(void);
void web_server_link_down(void);
bool web_server_try_link_down(resource_error_t *error);
bool web_requests_may_end(resource_error_t *error);
