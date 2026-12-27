/**
 * @file  fake_wifi_scan.h
 * @brief A Wi-Fi radio for the tests, with a clock of its own, so no test waits. It behaves as Arduino's does: 6 s after
 *        its start whoever asks for the result clears the bit of the running scan, and its end still comes.
 */
#pragma once

#include "services/wifi/wifi_scan_radio.h"

#include <cstring>
#include <functional>
#include <string>

inline WifiNetwork network_of(const char *ssid, int rssi)
{
    WifiNetwork network = {};
    strncpy(network.ssid, ssid, sizeof(network.ssid) - 1);
    network.rssi = rssi;
    network.auth = "open";
    return network;
}

class FakeWifiScan final : public WifiScanRadio, public WifiScanClock {
public:
    static constexpr std::chrono::milliseconds ARDUINO_GIVES_UP{ 6000 };

    /* What a test chooses */
    std::chrono::milliseconds takes{ 3000 };
    bool ends = true;
    bool is_refused = false;
    bool answers_to_stop = true;
    RadioScan how = RadioScan::Ended;
    std::vector<WifiNetwork> networks = { network_of("one", -50), network_of("two", -60) };
    std::function<void()> on_sleep = [] {};
    std::function<void()> on_take = [] {};

    /* What it sees */
    std::string log;
    std::chrono::milliseconds time{ 0 };

    void begin_for_somebody_else()
    {
        is_running_ = has_bit_ = true;
        is_ended_ = false;
        began_ = time;
    }

    /* As WiFi.scanComplete(), which the page for setting up Wi-Fi calls while a scan runs. */
    void somebody_asks_for_the_result()
    {
        if (is_running_ && time - began_ > ARDUINO_GIVES_UP) has_bit_ = false;
    }

    bool is_scanning() const { return is_running_; }

    RadioScan look() override
    {
        if (is_running_ && ends && time - began_ >= takes) end();
        if (is_running_) return has_bit_ ? RadioScan::Running : RadioScan::Unknown;
        return is_ended_ ? how : RadioScan::Unknown;
    }

    bool start() override
    {
        log += "start ";
        if (is_refused) return false;
        begin_for_somebody_else();
        return true;
    }

    void stop() override
    {
        log += "stop ";
        if (answers_to_stop) end();
    }

    void take(std::vector<WifiNetwork> &found) override
    {
        log += "take ";
        on_take();
        for (const WifiNetwork &network : networks) found.push_back(network);
    }

    void forget() override
    {
        log += "forget ";
        somebody_asks_for_the_result();
        is_ended_ = false;
    }

    std::chrono::milliseconds now() override { return time; }
    void sleep(std::chrono::milliseconds length) override
    {
        time += length;
        on_sleep();
    }

private:
    void end()
    {
        is_running_ = has_bit_ = false;
        is_ended_ = true;
    }

    std::chrono::milliseconds began_{ 0 };
    bool is_running_ = false;
    bool has_bit_ = false;
    bool is_ended_ = false;
};
