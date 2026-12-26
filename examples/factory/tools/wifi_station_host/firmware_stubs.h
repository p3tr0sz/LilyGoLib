/**
 * @file  firmware_stubs.h
 * @brief What wifi_resource_esp.cpp and web_link_gate.cpp take from hal_interface.h, web_server.h, web_provision.h,
 *        web_requests.h and web_tools.h. run_wifi_station_host_test.sh puts it in the place of these five.
 */
#pragma once

#include "lifecycle/app_resource.h"

#define FACTORY_WEB 1

void hw_wifi_autoconnect(void);
bool hw_wifi_station_wanted(void);
bool web_server_link_up(void);
void web_server_link_down(void);
bool web_provision_busy(void);
bool web_requests_may_end(resource_error_t *error);
bool web_requests_end(resource_error_t *error);
void web_requests_allow(void);
const char *tools_wifi_owner(void);
