/**
 * @file  wifi_scan_radio.h
 * @brief What a Wi-Fi scan needs from the platform: esp/ and sim/ implement it.
 */
#pragma once

#include "wifi_scan.h"

#include <chrono>
#include <vector>

enum class RadioScan : uint8_t {
    Running,
    Ended,                      /* its result can be taken */
    Interrupted,                /* it is over, and the driver says it did not succeed */
    Unknown,                    /* none runs and there is no result */
};

/* One task at a time. */
class WifiScanRadio {
public:
    /* Looking never changes anything about the scan. */
    virtual RadioScan look() = 0;
    /* false: the driver refused. */
    virtual bool start() = 0;
    /* Tells the driver to end the scan, if one runs; look() says when it has. */
    virtual void stop() = 0;
    /* Adds the networks of a scan that has ended. */
    virtual void take(std::vector<WifiNetwork> &found) = 0;
    /* Frees the result, and lets the next scan start even if this one never ended. */
    virtual void forget() = 0;

protected:
    ~WifiScanRadio() = default;
};

/* Time that setting the watch's clock does not move. */
class WifiScanClock {
public:
    virtual std::chrono::milliseconds now() = 0;
    virtual void sleep(std::chrono::milliseconds time) = 0;

protected:
    ~WifiScanClock() = default;
};
