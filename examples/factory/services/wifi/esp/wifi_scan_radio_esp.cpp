/**
 * @file  wifi_scan_radio_esp.cpp
 * @brief The Wi-Fi scan of the watch: Arduino's, which the WiFi app and the page for setting up Wi-Fi use too.
 *
 * WiFi.scanComplete() must not be asked while a scan runs. More than 6 s after its start (20 times the 300 ms of a
 * channel) it says WIFI_SCAN_FAILED and clears the bit of the running scan, although the driver goes on: on its network
 * the watch takes about 6.6 s. So look() reads the bits only. The driver's event at the end clears WIFI_SCANNING_BIT and
 * sets WIFI_SCAN_DONE_BIT, and from then on scanComplete() gives the number of networks.
 */
#ifdef ARDUINO

#include "../shared_wifi_scan.h"

#include "services/background_scans/background_scans.h"

#include <WiFi.h>
#include <atomic>
#include <esp_event.h>
#include <stdio.h>
#include <string.h>
#include <thread>

namespace {

/* How the driver ended the last scan. Arduino keeps only the number of networks, and that is 0 for one that failed.
 *
 * This is nearly always known before WIFI_SCAN_DONE_BIT is set: Arduino sets that later, on a task of its own. The task runs
 * on the other core, so it can be first. If look() comes just then, a scan that failed passes for one that found nothing, and
 * its empty list replaces the last one; a scan that was joined, not started here, passes for ended as the one before it. */
enum class DriverEnd : uint8_t { None, Nothing, Networks, Failure };

std::atomic<DriverEnd> s_driver_end{ DriverEnd::None };

void on_scan_done(void *, esp_event_base_t, int32_t, void *data)
{
    const auto *done = static_cast<const wifi_event_sta_scan_done_t *>(data);
    s_driver_end = done->status != 0 ? DriverEnd::Failure : done->number > 0 ? DriverEnd::Networks : DriverEnd::Nothing;
}

const char *auth_name(uint8_t auth)
{
    switch (auth) {
    case WIFI_AUTH_OPEN: return "open";
    case WIFI_AUTH_WEP: return "wep";
    case WIFI_AUTH_WPA_PSK: return "wpa";
    case WIFI_AUTH_WPA2_PSK: return "wpa2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "wpa/wpa2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "wpa2-ent";
    case WIFI_AUTH_WPA3_PSK: return "wpa3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "wpa2/wpa3";
    default: return "other";
    }
}

class ArduinoWifiScan final : public WifiScanRadio {
public:
    RadioScan look() override
    {
        const int bits = WiFi.getStatusBits();
        if (bits & WIFI_SCANNING_BIT) return RadioScan::Running;
        if (!(bits & WIFI_SCAN_DONE_BIT)) return RadioScan::Unknown;
        const DriverEnd end = s_driver_end;
        if (end == DriverEnd::Failure) return RadioScan::Interrupted;
        /* Networks, but none in Arduino's list: there was no memory for it. */
        if (end == DriverEnd::Networks && WiFi.scanComplete() <= 0) return RadioScan::Interrupted;
        return RadioScan::Ended;
    }

    bool start() override
    {
        /* Needs Wi-Fi to run; without the handler only the reason of a failure is missing. */
        if (!is_listening_) {
            is_listening_ = esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_SCAN_DONE, on_scan_done, nullptr) == ESP_OK;
        }
        s_driver_end = DriverEnd::None;
        return WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
    }

    void stop() override { wifi_driver_scan_stop(); }

    void take(std::vector<WifiNetwork> &found) override
    {
        const int count = WiFi.scanComplete();
        if (count <= 0) return;
        found.reserve(count);
        for (int i = 0; i < count; i++) {
            WifiNetwork network;
            memset(&network, 0, sizeof(network));
            snprintf(network.ssid, sizeof(network.ssid), "%s", WiFi.SSID(i).c_str());
            snprintf(network.bssid, sizeof(network.bssid), "%s", WiFi.BSSIDstr(i).c_str());
            network.rssi = WiFi.RSSI(i);
            network.channel = WiFi.channel(i);
            network.auth = auth_name(WiFi.encryptionType(i));
            found.push_back(network);
        }
    }

    void forget() override
    {
        /* Of a scan whose end never came the bit would stay, and every later scan would wait for that one. */
        if (WiFi.getStatusBits() & WIFI_SCANNING_BIT) WiFi.scanComplete();
        WiFi.scanDelete();
    }

private:
    bool is_listening_ = false;
};

class SteadyClock final : public WifiScanClock {
public:
    std::chrono::milliseconds now() override
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch());
    }
    void sleep(std::chrono::milliseconds time) override { std::this_thread::sleep_for(time); }
};

}   // namespace

SharedWifiScan &shared_wifi_scan()
{
    static ArduinoWifiScan radio;
    static SteadyClock clock;
    static SharedWifiScan scan(radio, clock);
    return scan;
}

#endif /* ARDUINO */
