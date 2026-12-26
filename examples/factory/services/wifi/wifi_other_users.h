/**
 * @file  wifi_other_users.h
 * @brief What Wi-Fi has to ask the web desktop, which has these functions: who else uses the radio its own way.
 */
#pragma once

/* The web Wi-Fi tool holding the radio now ("Wi-Fi Sniffer"), or NULL. Any thread. web_tools.cpp. */
const char *tools_wifi_owner(void);

/* Setup from the phone is active or in the middle of starting: the SoftAP is spoken for. web_provision.cpp. */
bool web_provision_busy(void);
