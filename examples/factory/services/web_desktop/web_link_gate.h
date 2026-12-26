/**
 * @file  web_link_gate.h
 * @brief The gate (core/lifecycle/resource_gate.h) of the web desktop's network link: the HTTP server, mDNS and the
 *        watch's own access point run while Wi-Fi runs and no open app pauses the desktop. The tools, the automation
 *        rules, the PIN and the paired browsers stay either way (web_server_link_down()).
 *
 * Wi-Fi only wants it: when the server does not start, Wi-Fi stays up for everybody else, and the main loop tries the
 * server again (wifi_retry). UI thread.
 */
#pragma once

#include "core/lifecycle/resource_gate.h"

extern resource_gate_t web_link_gate;

/* For whoever pauses the link: a part that only asks, refused while the server is in a request that must not be cut (a
 * firmware update); and one that ends the requests, stops the server and takes the link down, refused when one of them
 * does not end in time (web_server_try_link_down()). The gate cannot refuse any more, so this comes before its hush. */
extern const app_resource_t web_link_may_drop;
extern const app_resource_t web_link_dropped;
