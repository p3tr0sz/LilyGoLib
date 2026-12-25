/**
 * @file  WiFi.h
 * @brief The Arduino core's WiFi object and the Wi-Fi driver, as far as wifi_resource_esp.cpp uses
 *        them, for wifi_station_host_test.cpp. fake_wifi.cpp says what is modelled and from where.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

uint32_t millis();

enum wifi_mode_t { WIFI_MODE_NULL, WIFI_MODE_STA };
#define WIFI_OFF WIFI_MODE_NULL
#define WIFI_STA WIFI_MODE_STA

enum wl_status_t { WL_NO_SSID_AVAIL = 1, WL_CONNECTED = 3, WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_DISCONNECTED };

enum wifi_err_reason_t {
    WIFI_REASON_AUTH_EXPIRE = 2,
    WIFI_REASON_ASSOC_LEAVE = 8,
    WIFI_REASON_BEACON_TIMEOUT = 200,
    WIFI_REASON_NO_AP_FOUND = 201,
    WIFI_REASON_AUTH_FAIL = 202,
};

enum WiFiEvent_t {
    ARDUINO_EVENT_WIFI_STA_DISCONNECTED,
    ARDUINO_EVENT_WIFI_STA_GOT_IP,
    ARDUINO_EVENT_WIFI_STA_LOST_IP,
    ARDUINO_EVENT_WIFI_STA_STOP,
};

struct wifi_event_sta_disconnected_t {
    uint8_t ssid[32], ssid_len, bssid[6], reason;
    int8_t rssi;
};

struct arduino_event_t {
    WiFiEvent_t event_id;
    struct { wifi_event_sta_disconnected_t wifi_sta_disconnected; } event_info;
};

class FakeWiFi {
public:
    void onEvent(void (*callback)(arduino_event_t *), WiFiEvent_t event);
    bool mode(wifi_mode_t mode);
    wifi_mode_t getMode();
    wl_status_t begin(const char *ssid, const char *password, int32_t channel = 0, const uint8_t *bssid = NULL,
                      bool connect = true);
    bool reconnect();
    bool disconnect(bool wifioff = false);
    bool isConnected();
    wl_status_t status();
    void _setStatus(wl_status_t status);
    const char *disconnectReasonName(wifi_err_reason_t) { return ""; }
};
extern FakeWiFi WiFi;

/* ---------------------------------------------------------------- for the tests */

struct FakeNetwork {
    bool in_range;
    uint32_t scan_ms, join_ms;      /* from the connect to found, and to an address */
};

struct FakeRadio {
    bool starts = true;             /* false: no memory for the driver */
    bool events_late = false;       /* events wait until deliver_events(), not for a call to end */
    int joins = 0, joins_cut_off = 0;
};
extern FakeRadio fake_radio;

void fake_network(const char *ssid, const FakeNetwork &network);
void fake_time_passes(uint32_t ms);         /* the driver works on, events arrive */
void fake_loss(uint8_t reason);             /* the router lets go */
void fake_deliver_events();
std::string fake_network_joined();          /* with an address, or empty */
