/**
 * @file  wifi_pause.h
 * @brief What comes before every pause of Wi-Fi, whoever it is for (lifecycle/announced_pause.h).
 */
#pragma once

#include "../app_resource.h"

/* The question: refused while a web Wi-Fi tool holds the radio ("Stop Wi-Fi Sniffer first."), because its capture or
 * access point would be cut off, and while a firmware update is written. */
extern const app_resource_t wifi_may_pause;

/* The requests of the web desktop end, where its link goes with Wi-Fi (wifi_runner.h). */
extern const app_resource_t wifi_requests_ended;
