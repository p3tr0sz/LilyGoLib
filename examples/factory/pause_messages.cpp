/**
 * @file  pause_messages.cpp
 * @brief What the web desktop is told before its connection goes (pause_messages.h).
 */
#include "services/web_desktop/pause_messages.h"

#include "hal_interface.h"   /* FACTORY_WEB */

#if FACTORY_WEB

#include "core/lifecycle/open_app_lease.h"
#include "web_internal.h"     /* web_json_str */
#include "web_server.h"       /* web_events_publish */

#include <string>

static std::string app_member()
{
    std::string json = "\"app\":";
    web_json_str(json, open_app_lease_app());
    return json;
}

void tell_desktop_wifi_pauses(const char *by)
{
    std::string json = "{\"by\":";
    web_json_str(json, by);
    json += "," + app_member() + "}";
    web_events_publish("system.wifi.pausing", json.c_str());
}

void tell_desktop_it_pauses(const char *)
{
    web_events_publish("system.desktop.pausing", ("{" + app_member() + "}").c_str());
}

#else

void tell_desktop_wifi_pauses(const char *) {}
void tell_desktop_it_pauses(const char *) {}

#endif
