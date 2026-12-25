#if defined(WIFI_STATION_HOST_TEST)
/**
 * @file  fake_wifi.cpp
 * @brief The Arduino core and the Wi-Fi driver for wifi_station_host_test.cpp (WiFi.h).
 *
 * Modelled after Arduino 2.0.17 (WiFiSTA.cpp, WiFiGeneric.cpp) and libnet80211.a for the ESP32-S3.
 * Only what decided a fault so far; look it up again when the core is updated:
 *   - begin() with a network always disconnects first; begin() without one does nothing while the
 *     status says "connected"
 *   - after the first failure since start-up the core disconnects and joins once more by itself
 *   - the status does not change for AUTH_EXPIRE
 *   - cutting off a join reports AUTH_FAIL once it authenticates, and nothing while it scans
 *   - a disconnect event names the network the driver was set to when it happened
 */
#include "WiFi.h"

#include <string.h>

#include <deque>
#include <map>

FakeWiFi WiFi;
FakeRadio fake_radio;

static uint32_t s_ms = 1000;
uint32_t millis() { return s_ms; }

/* ---------------------------------------------------------------- the driver */

enum class Radio { Idle, Scanning, Authenticating, OnNetwork };

static std::map<std::string, FakeNetwork> s_networks;
static std::string s_ssid;
static Radio s_radio = Radio::Idle;
static uint32_t s_connect_ms;
static wifi_mode_t s_mode = WIFI_MODE_NULL;
static std::deque<arduino_event_t> s_events;

static void post(WiFiEvent_t id, uint8_t reason = 0)
{
    arduino_event_t event = {};
    event.event_id = id;
    wifi_event_sta_disconnected_t &detail = event.event_info.wifi_sta_disconnected;
    detail.reason = reason;
    detail.ssid_len = (uint8_t)s_ssid.size();
    memcpy(detail.ssid, s_ssid.data(), s_ssid.size());
    s_events.push_back(event);
}

/* On the watch the event task runs before the main loop goes on. */
static void end_of_driver_call()
{
    if (!fake_radio.events_late) fake_deliver_events();
}

static void end_link(uint8_t reason)
{
    s_radio = Radio::Idle;
    post(ARDUINO_EVENT_WIFI_STA_DISCONNECTED, reason);
}

static bool driver_disconnect()
{
    if (s_mode != WIFI_MODE_STA) return false;
    if (s_radio == Radio::Scanning || s_radio == Radio::Authenticating) fake_radio.joins_cut_off++;
    if (s_radio == Radio::OnNetwork) end_link(WIFI_REASON_ASSOC_LEAVE);
    if (s_radio == Radio::Authenticating) end_link(WIFI_REASON_AUTH_FAIL);
    s_radio = Radio::Idle;
    end_of_driver_call();
    return true;
}

static bool driver_connect()
{
    if (s_mode != WIFI_MODE_STA) return false;
    if (s_radio != Radio::Idle) return true;
    s_radio = Radio::Scanning;
    s_connect_ms = s_ms;
    fake_radio.joins++;
    return true;
}

static void driver_works()
{
    const FakeNetwork network = s_networks[s_ssid];
    const uint32_t age = s_ms - s_connect_ms;
    if (s_radio == Radio::Scanning && age >= network.scan_ms) {
        if (network.in_range) s_radio = Radio::Authenticating;
        else end_link(WIFI_REASON_NO_AP_FOUND);
    }
    if (s_radio == Radio::Authenticating && age >= network.join_ms) {
        s_radio = Radio::OnNetwork;
        post(ARDUINO_EVENT_WIFI_STA_GOT_IP);
    }
}

/* ---------------------------------------------------------------- the core */

static wl_status_t s_status = WL_DISCONNECTED;
static void (*s_callback)(arduino_event_t *);

static void join_as_the_core_does()
{
    driver_disconnect();
    if (s_status != WL_CONNECTED) driver_connect();
}

static void core_disconnected(uint8_t reason)
{
    static bool first = true;
    if (reason == WIFI_REASON_NO_AP_FOUND) s_status = WL_NO_SSID_AVAIL;
    else if (reason == WIFI_REASON_AUTH_FAIL && !first) s_status = WL_CONNECT_FAILED;
    else if (reason == WIFI_REASON_BEACON_TIMEOUT) s_status = WL_CONNECTION_LOST;
    else if (reason != WIFI_REASON_AUTH_EXPIRE) s_status = WL_DISCONNECTED;
    if (reason == WIFI_REASON_ASSOC_LEAVE || !first) return;
    first = false;
    join_as_the_core_does();
}

void fake_deliver_events()
{
    static bool delivering = false;
    if (delivering) return;
    delivering = true;
    while (!s_events.empty()) {
        arduino_event_t event = s_events.front();
        s_events.pop_front();
        if (event.event_id == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
            core_disconnected(event.event_info.wifi_sta_disconnected.reason);
        } else if (event.event_id == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
            s_status = WL_CONNECTED;
        }
        if (s_callback) s_callback(&event);
    }
    delivering = false;
}

void FakeWiFi::onEvent(void (*callback)(arduino_event_t *), WiFiEvent_t) { s_callback = callback; }
wifi_mode_t FakeWiFi::getMode() { return s_mode; }
wl_status_t FakeWiFi::status() { return s_status; }
void FakeWiFi::_setStatus(wl_status_t status) { s_status = status; }
bool FakeWiFi::isConnected() { return s_status == WL_CONNECTED; }
bool FakeWiFi::disconnect(bool) { return driver_disconnect(); }
bool FakeWiFi::reconnect() { return driver_disconnect() && driver_connect(); }

bool FakeWiFi::mode(wifi_mode_t mode)
{
    if (mode == s_mode) return true;
    if (mode == WIFI_MODE_STA && !fake_radio.starts) return false;
    if (mode == WIFI_MODE_NULL) {
        if (s_radio == Radio::OnNetwork) end_link(WIFI_REASON_ASSOC_LEAVE);
        s_radio = Radio::Idle;
        post(ARDUINO_EVENT_WIFI_STA_STOP);
    }
    s_mode = mode;
    end_of_driver_call();
    return true;
}

wl_status_t FakeWiFi::begin(const char *ssid, const char *, int32_t, const uint8_t *, bool connect)
{
    if (!mode(WIFI_MODE_STA)) return WL_CONNECT_FAILED;
    driver_disconnect();
    s_ssid = ssid;
    if (connect) driver_connect();
    return s_status;
}

/* ---------------------------------------------------------------- for the tests */

void fake_network(const char *ssid, const FakeNetwork &network) { s_networks[ssid] = network; }
std::string fake_network_joined() { return s_radio == Radio::OnNetwork ? s_ssid : std::string(); }

void fake_time_passes(uint32_t ms)
{
    s_ms += ms;
    driver_works();
    fake_deliver_events();
}

void fake_loss(uint8_t reason)
{
    end_link(reason);
    fake_deliver_events();
}
#endif /* WIFI_STATION_HOST_TEST */
