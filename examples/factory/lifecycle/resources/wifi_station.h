/**
 * @file  wifi_station.h
 * @brief The watch as a station: the user's joins and the rejoins go through here, so that a
 *        rejoin does not cut off a join that is still running, and the watch's own access point
 *        asks here when to open and close. The Wi-Fi tools join by themselves (WiFi.begin(),
 *        WiFi.reconnect()) while they hold the radio. The decisions are station_recovery.h;
 *        wifi_resource_esp.cpp carries them out. Watch only, UI thread.
 */
#pragma once

#include "../station_recovery.h"

/* Joins this network now and cuts off a join that is running: for hw_set_wifi_connect(). */
void wifi_station_join(const char *ssid, const char *password);

/* Leaves the network, or gives up the running join: for hw_wifi_disconnect(). */
void wifi_station_leave(void);

/* About once a second while the web desktop runs and may open the access point. */
AccessPointStep wifi_station_access_point_step(AccessPoint access_point);
