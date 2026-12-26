#include "wifi_scan_and_wait.h"

namespace {

using std::chrono::milliseconds;

constexpr milliseconds LOOK_EVERY(100);
/* On its network the watch takes about 6.6 s. */
constexpr milliseconds LONGEST_SCAN(15000);
/* Arduino gives a scan up after 6 s when anybody asks it for the result. The driver goes on, and its end still comes. */
constexpr milliseconds LONGEST_UNKNOWN(3000);
/* The driver normally ends within a few ms. */
constexpr milliseconds LONGEST_STOP(300);
constexpr milliseconds LOOK_AT_STOP_EVERY(10);

WifiScanEnd wait_for_the_end(WifiScanRadio &radio, WifiScanClock &clock, const WifiScanHasToEnd &has_to_end)
{
    const milliseconds began = clock.now();
    milliseconds last_known = began;
    while (!has_to_end()) {
        const RadioScan scan = radio.look();
        if (scan == RadioScan::Ended) return WifiScanEnd::Complete;
        if (scan == RadioScan::Interrupted) return WifiScanEnd::Failed;
        const milliseconds now = clock.now();
        if (scan == RadioScan::Running) last_known = now;
        if (now - last_known >= LONGEST_UNKNOWN || now - began >= LONGEST_SCAN) return WifiScanEnd::Failed;
        clock.sleep(LOOK_EVERY);
    }
    return WifiScanEnd::Stopped;
}

bool is_over(RadioScan scan)
{
    return scan == RadioScan::Ended || scan == RadioScan::Interrupted;
}

/* Whatever look() says: after Arduino gave the scan up it is Unknown, and the driver goes on. */
void stop(WifiScanRadio &radio, WifiScanClock &clock)
{
    radio.stop();
    const milliseconds began = clock.now();
    while (!is_over(radio.look()) && clock.now() - began < LONGEST_STOP) clock.sleep(LOOK_AT_STOP_EVERY);
}

}   // namespace

WifiScanEnd wifi_scan_and_wait(WifiScanRadio &radio, WifiScanClock &clock, std::vector<WifiNetwork> &found,
                               const WifiScanHasToEnd &has_to_end)
{
    found.clear();
    if (has_to_end()) return WifiScanEnd::Stopped;
    const bool is_joined = radio.look() == RadioScan::Running;
    if (!is_joined && !radio.start()) return WifiScanEnd::Failed;
    const WifiScanEnd end = wait_for_the_end(radio, clock, has_to_end);
    if (end == WifiScanEnd::Complete) radio.take(found);
    else stop(radio, clock);
    if (!is_joined || end != WifiScanEnd::Complete) radio.forget();
    return end;
}
