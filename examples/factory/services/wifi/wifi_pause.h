/**
 * @file  wifi_pause.h
 * @brief What comes before every pause of Wi-Fi, whoever it is for (core/lifecycle/announced_pause.h). A pause of the web
 *        desktop alone asks the same question.
 */
#pragma once

#include "core/lifecycle/app_resource.h"

/* The question: refused while a web Wi-Fi tool holds the radio ("Stop Wi-Fi Sniffer first."), because its capture or
 * access point would be cut off, and while a firmware update is written. */
extern const app_resource_t wifi_may_pause;

/* The link of the web desktop goes first, where it goes with Wi-Fi (wifi_runner.h): its server can still refuse then. */
extern const app_resource_t wifi_web_link_dropped;
