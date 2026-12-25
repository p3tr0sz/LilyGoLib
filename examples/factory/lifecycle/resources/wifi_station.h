/**
 * @file  wifi_station.h
 * @brief The watch as a station: every join goes through here, so that no join cuts off another
 *        one, and the watch's own access point asks here when to open and close. The decisions
 *        are station_recovery.h; wifi_resource_esp.cpp carries them out. Watch only, UI thread.
 */
#pragma once

#include "../station_recovery.h"

/* Joins this network now, also when another join is running: for hw_set_wifi_connect(). */
void wifi_station_join(const char *ssid, const char *password);

/* About once a second while the web desktop runs and may open the access point. */
AccessPointStep wifi_station_access_point_step(AccessPoint access_point);
