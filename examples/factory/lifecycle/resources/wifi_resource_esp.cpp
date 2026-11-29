/**
 * @file  wifi_resource_esp.cpp
 * @brief The Wi-Fi runner's parts on the watch (wifi_runner.h).
 */
#ifdef ARDUINO

#include "wifi_runner.h"

#include "../station_rejoin.h"
#include "../../hal_interface.h"
#include "../../web_server.h"

#include <WiFi.h>

/* ---------------------------------------------------------------- radio */

/* Nothing to start: setup() brings the network stack up and turns the driver off again
 * (factory.ino: WiFi.disconnect(true) deinits it), and the driver comes back whenever something
 * uses it: the rejoin (WiFi.begin), a scan, an access point. Down turns it off (esp_wifi_stop and
 * esp_wifi_deinit), which gives its internal RAM back; WiFi.onEvent handlers stay registered.
 *
 * Assumes no Wi-Fi tool holds the radio (tools_wifi_claim) while the gate is hushed: the only
 * hush is the Bluetooth coexistence policy, which refuses Bluetooth while a claim is held, so no
 * access point, promiscuous capture or ESP-NOW session is cut off here. */
static bool radio_ready(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    (void)error;
    return true;
}

static void radio_off(const app_resource_t *self)
{
    (void)self;
    WiFi.mode(WIFI_OFF);
}

const app_resource_t wifi_radio = { "Wi-Fi radio", radio_ready, radio_off, NULL };

/* ---------------------------------------------------------------- rejoin */

/* Connected, or a join was asked for and Wi-Fi was not turned off since. */
static bool station_on_network(void)
{
    return WiFi.isConnected() || hw_wifi_station_wanted();
}

static station_rejoin_t s_rejoin = STATION_REJOIN_INIT(hw_wifi_autoconnect, station_on_network);

const app_resource_t wifi_rejoin = { "Wi-Fi rejoin", station_rejoin_acquire, station_rejoin_release, &s_rejoin };

/* ---------------------------------------------------------------- web desktop link */

/* Up does nothing while the link is not down, so at boot (the server starts just after and
 * takes its own want) it is a no-op. */
static bool link_up(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
#if FACTORY_WEB
    if (!web_server_link_up()) {
        resource_error_set(error, "The web desktop couldn't get back online.");
        return false;
    }
#else
    (void)error;
#endif
    return true;
}

static void link_down(const app_resource_t *self)
{
    (void)self;
#if FACTORY_WEB
    web_server_link_down();
#endif
}

const app_resource_t wifi_web_link = { "Web desktop link", link_up, link_down, NULL };

#endif /* ARDUINO */
