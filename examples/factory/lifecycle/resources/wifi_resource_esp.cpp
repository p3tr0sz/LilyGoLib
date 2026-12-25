/**
 * @file  wifi_resource_esp.cpp
 * @brief The Wi-Fi runner's parts on the watch (wifi_runner.h).
 */
#ifdef ARDUINO

#include "wifi_runner.h"
#include "wifi_resource.h"     /* wifi_switch_is_on */
#include "wifi_station.h"

#include "../lifecycle_log.h"
#include "../station_log.h"
#include "../station_rejoin.h"
#include "../../hal_interface.h"
#include "../../web_server.h"
#if FACTORY_WEB
#include "../../web_provision.h"
#include "../../web_tools.h"
#endif

#include <WiFi.h>

#include <mutex>
#include <stdio.h>
#include <string>
#include <string_view>

/* ---------------------------------------------------------------- station */

/* Told by the event task and asked by the UI thread, so only used with the lock held. The time is
 * read with the lock held too: a time from before an event would lie before that event. */
static std::mutex s_station_mx;
static StationRecovery s_recovery;
static StationLog s_log;

static bool worth_telling(size_t failure)
{
    std::lock_guard<std::mutex> lock(s_station_mx);
    return s_log.tell_failure(failure);
}

static void log_disconnect(const wifi_event_sta_disconnected_t &event)
{
    if (!worth_telling(event.reason)) return;
    char line[96];
    snprintf(line, sizeof(line), "wifi: off the network, reason %u %s, signal %d", (unsigned)event.reason,
             WiFi.disconnectReasonName((wifi_err_reason_t)event.reason), (int)event.rssi);
    lifecycle_log(line);
}

static void station_disconnected(const wifi_event_sta_disconnected_t &event)
{
    log_disconnect(event);
    const std::string_view network((const char *)event.ssid, event.ssid_len);
    const StationDisconnect disconnect = { event.reason, network, WiFi.isConnected() };
    if (disconnect.core_says_connected) WiFi._setStatus(WL_DISCONNECTED);    /* so that no one believes it */
    std::lock_guard<std::mutex> lock(s_station_mx);
    s_recovery.disconnected(millis(), disconnect);
}

static void station_got_address(void)
{
    unsigned joins;
    {
        std::lock_guard<std::mutex> lock(s_station_mx);
        s_recovery.got_address();
        joins = s_log.back_on_the_network();
    }
    char line[64];
    snprintf(line, sizeof(line), "wifi: on the network, joins since the loss: %u", joins);
    lifecycle_log(line);
}

static void station_left(void)
{
    std::lock_guard<std::mutex> lock(s_station_mx);
    s_recovery.left(millis());
}

/* Runs on the core's event task, after the core has handled the event itself. */
static void station_event(arduino_event_t *event)
{
    switch (event->event_id) {
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            station_disconnected(event->event_info.wifi_sta_disconnected);
            break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            station_got_address();
            break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
        case ARDUINO_EVENT_WIFI_STA_STOP:
            station_left();
            break;
        default:
            break;
    }
}

static void listen_to_the_station(void)
{
    static bool listening = false;
    if (listening) return;
    listening = true;
    for (WiFiEvent_t event : { ARDUINO_EVENT_WIFI_STA_DISCONNECTED, ARDUINO_EVENT_WIFI_STA_GOT_IP,
                               ARDUINO_EVENT_WIFI_STA_LOST_IP, ARDUINO_EVENT_WIFI_STA_STOP }) {
        WiFi.onEvent(station_event, event);
    }
}

static bool worth_telling_join(const char *ssid)
{
    static std::string last_ssid;            /* UI thread only */
    std::lock_guard<std::mutex> lock(s_station_mx);
    if (last_ssid != ssid) s_log.start_over();
    last_ssid = ssid;
    return s_log.tell_join();
}

/* In two steps, so that the result of a join that is cut off here comes before the new join counts:
 * begin() without connecting ends the old one and sets the network, reconnect() starts the new one
 * and says whether it could. */
void wifi_station_join(const char *ssid, const char *password)
{
    listen_to_the_station();
    if (worth_telling_join(ssid)) lifecycle_log("wifi: joining");
    WiFi.begin(ssid, password, 0, NULL, false);
    {
        std::lock_guard<std::mutex> lock(s_station_mx);
        s_recovery.join_started(millis(), ssid);
    }
    if (WiFi.reconnect()) return;
    const bool radio_on = WiFi.getMode() & WIFI_MODE_STA;
    if (worth_telling(StationLog::refused)) {
        lifecycle_log(radio_on ? "wifi: the join was refused" : "wifi: the join was refused, the radio did not start");
    }
    std::lock_guard<std::mutex> lock(s_station_mx);
    s_recovery.join_refused(millis());
}

void wifi_station_leave(void)
{
    WiFi.disconnect(false);
    std::lock_guard<std::mutex> lock(s_station_mx);
    s_recovery.join_cancelled();
}

AccessPointStep wifi_station_access_point_step(AccessPoint access_point)
{
    std::lock_guard<std::mutex> lock(s_station_mx);
    return s_recovery.access_point_step(millis(), access_point);
}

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
    listen_to_the_station();
    return true;
}

static void radio_off(const app_resource_t *self)
{
    (void)self;
    WiFi.mode(WIFI_OFF);
    std::lock_guard<std::mutex> lock(s_station_mx);
    s_recovery.radio_off();
    s_log.start_over();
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

static NextJoin next_join(void)
{
    const bool should_be_on = station_should_be_on();
    std::lock_guard<std::mutex> lock(s_station_mx);
    if (should_be_on) return s_recovery.next_join(millis());
    s_recovery.leave_alone(millis());
    return NextJoin::Wait;
}

void wifi_station_keep(uint32_t now_ms)
{
    static uint32_t last_ms = 0;
    if (now_ms - last_ms < 1000) return;         /* once a second is plenty */
    last_ms = now_ms;
    const NextJoin next = next_join();
    if (next == NextJoin::Wait) return;
    if (next == NextJoin::JoinAfterNoResult && worth_telling(StationLog::no_result)) {
        lifecycle_log("wifi: the join had no result, giving it up");
    }
    hw_wifi_autoconnect();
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

#endif /* ARDUINO */
