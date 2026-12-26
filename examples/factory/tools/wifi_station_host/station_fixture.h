/**
 * @file  station_fixture.h
 * @brief The firmware around wifi_resource_esp.cpp for its host tests: what it asks the rest of the
 *        firmware, a main loop, and a watch that is on its network "home".
 *
 * Every test runs in a process of its own, because the firmware file starts up only once.
 */
#pragma once

#include "../host_test.h"
#include "WiFi.h"
#include "firmware_stubs.h"
#include "lifecycle/resources/wifi_resource.h"
#include "lifecycle/resources/wifi_other_users.h"
#include "lifecycle/resources/wifi_runner.h"
#include "lifecycle/resources/wifi_station.h"

struct FakeFirmware {
    bool wanted = false, phone_setup = false, switched_on = true;
    bool answers_requests = true, is_in_an_update = false;          /* the web server */
    bool server_stops = true, server_starts = true;
    const char *tool = "";                      /* the Wi-Fi tool that has the radio */
    AccessPoint access_point = AccessPoint::Closed;
    int access_point_opened = 0, log_lines = 0;
};
extern FakeFirmware firmware;

void join(const char *ssid, const char *password = "a password");
void run(int seconds);
int seconds_until_joined();

/* On the network "home", which takes three seconds to join. */
void start_up();
/* The same, with the core's own second join used up and the counters of fake_radio at zero. */
void start_up_after_a_loss();
