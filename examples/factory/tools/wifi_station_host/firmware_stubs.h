/**
 * @file  firmware_stubs.h
 * @brief What wifi_resource_esp.cpp takes from hal_interface.h, web_server.h, web_provision.h and
 *        web_tools.h. run_wifi_station_host_test.sh puts it in the place of these four.
 */
#pragma once

#define FACTORY_WEB 1

void hw_wifi_autoconnect(void);
bool hw_wifi_station_wanted(void);
bool web_server_link_up(void);
void web_server_link_down(void);
bool web_provision_busy(void);
const char *tools_wifi_owner(void);
