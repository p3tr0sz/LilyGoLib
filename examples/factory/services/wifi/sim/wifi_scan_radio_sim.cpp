/**
 * @file  wifi_scan_radio_sim.cpp
 * @brief The Wi-Fi scan of the simulator: a few networks after a second.
 */
#ifndef ARDUINO

#include "../shared_wifi_scan.h"
#include "next_wifi_scan.h"

#include <atomic>
#include <thread>

namespace {

using std::chrono::milliseconds;

constexpr milliseconds SCAN_TIME(1000);

/* The last name is as long as one can be. */
constexpr WifiNetwork NETWORKS[] = {
    { "LilyGo-AABB0", "a4:cf:12:aa:bb:c0", -42, 6, "wpa2" },
    { "Home Network 5G", "3c:84:6a:10:22:31", -58, 36, "wpa2/wpa3" },
    { "Cafe Guest", "f0:9f:c2:7a:01:9e", -71, 11, "open" },
    { "Lab PMF", "f0:9f:c2:7a:01:9f", -72, 3, "wpa3" },
    { "Office", "00:1d:7e:55:42:10", -77, 1, "wpa2-ent" },
    { "Neighbour's very long network na", "b0:be:76:43:19:aa", -84, 1, "wpa" },
};

std::atomic<NextWifiScan> s_next{ NextWifiScan::FindsNetworks };

class SteadyClock final : public WifiScanClock {
public:
    milliseconds now() override
    {
        return std::chrono::duration_cast<milliseconds>(std::chrono::steady_clock::now().time_since_epoch());
    }
    void sleep(milliseconds time) override { std::this_thread::sleep_for(time); }
};

class SimulatedWifiScan final : public WifiScanRadio {
public:
    explicit SimulatedWifiScan(WifiScanClock &clock) : clock_(clock) {}

    RadioScan look() override
    {
        if (!has_started_) return RadioScan::Unknown;
        if (!is_stopped_ && clock_.now() - began_ < SCAN_TIME) return RadioScan::Running;
        return is_stopped_ || how_ == NextWifiScan::Fails ? RadioScan::Interrupted : RadioScan::Ended;
    }

    bool start() override
    {
        how_ = s_next.exchange(NextWifiScan::FindsNetworks);
        began_ = clock_.now();
        has_started_ = true;
        is_stopped_ = false;
        return true;
    }

    void stop() override { is_stopped_ = true; }

    void take(std::vector<WifiNetwork> &found) override
    {
        if (how_ == NextWifiScan::FindsNetworks) found.assign(std::begin(NETWORKS), std::end(NETWORKS));
    }

    void forget() override { has_started_ = false; }

private:
    WifiScanClock &clock_;
    milliseconds began_{ 0 };
    NextWifiScan how_ = NextWifiScan::FindsNetworks;
    bool has_started_ = false;
    bool is_stopped_ = false;
};

}   // namespace

void sim_next_wifi_scan(NextWifiScan next)
{
    s_next = next;
}

SharedWifiScan &shared_wifi_scan()
{
    static SteadyClock clock;
    static SimulatedWifiScan radio(clock);
    /* Never destroyed: a scan may still run on its own task when the simulator quits. */
    static SharedWifiScan &scan = *new SharedWifiScan(radio, clock);
    return scan;
}

#endif /* !ARDUINO */
