/**
 * @file  wifi_resource_esp.cpp
 * @brief The Wi-Fi runner's parts on the watch (wifi_runner.h).
 */
#ifdef ARDUINO

#include "wifi_runner.h"
#include "wifi_resource.h"     /* wifi_switch_is_on */

#include "../lifecycle_log.h"
#include "../station_keeper.h"
#include "../station_rejoin.h"
#include "../../hal_interface.h"
#include "../../web_server.h"
#if FACTORY_WEB
#include "../../web_provision.h"
#include "../../web_requests.h"
#include "../../web_tools.h"
#endif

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

/* Only while the user's Wi-Fi switch is on: with it off the radio may still run for the web
 * desktop (its own access point) or a Wi-Fi app, but the station stays off the network. */
static void rejoin_while_switched_on(void)
{
    if (wifi_switch_is_on()) hw_wifi_autoconnect();
}

static station_rejoin_t s_rejoin = STATION_REJOIN_INIT(rejoin_while_switched_on, station_on_network);

const app_resource_t wifi_rejoin = { "Wi-Fi rejoin", station_rejoin_acquire, station_rejoin_release, &s_rejoin };

/* ---------------------------------------------------------------- keeper */

/* On a network is where the station belongs while the user's switch is on, Wi-Fi runs (not
 * paused for Bluetooth), a join was asked for and not undone by "Disconnect", and nothing else
 * is using the radio its own way: a web Wi-Fi tool holding it, or setup from the phone. */
static bool station_should_be_on(void)
{
    if (!wifi_switch_is_on() || !resource_gate_running(&wifi_gate) || !hw_wifi_station_wanted()) return false;
#if FACTORY_WEB
    const char *tool = tools_wifi_owner();
    if ((tool && *tool) || web_provision_busy()) return false;
#endif
    return true;
}

static bool station_connected(void)
{
    return WiFi.isConnected();
}

static station_keeper_t s_keeper = STATION_KEEPER_INIT(station_should_be_on, station_connected,
                                                       hw_wifi_autoconnect, 5000, 15000);

void wifi_station_keep(uint32_t now_ms)
{
    static uint32_t last_ms = 0;
    if (now_ms - last_ms < 1000) return;         /* once a second is plenty */
    last_ms = now_ms;
    if (station_keeper_poll(&s_keeper, now_ms)) lifecycle_log("Wi-Fi dropped off its network: rejoining");
}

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

/* ---------------------------------------------------------------- requests, before a pause */

static bool requests_end(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
#if FACTORY_WEB
    return web_requests_end(error);
#else
    (void)error;
    return true;
#endif
}

static void requests_allow(const app_resource_t *self)
{
    (void)self;
#if FACTORY_WEB
    web_requests_allow();
#endif
}

const app_resource_t web_requests_ended = { "Web desktop requests", requests_end, requests_allow, NULL };

#endif /* ARDUINO */
