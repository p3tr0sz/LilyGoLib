/**
 * @file  scan_plan.h
 * @brief How the person wants to scan, and when the next scan is due.
 */
#pragma once

#include <cstdint>

namespace ble_scan {

enum class ScanEvery : uint8_t { Seconds15, Seconds30, Seconds60 };

uint32_t interval_ms(ScanEvery every);

/* Plain data: it is kept byte by byte while the app is closed. */
struct ScanOptions {
    bool is_active = true;              /* asks each device for more */
    bool is_named_only = true;
    bool is_auto_refresh = true;
    ScanEvery every = ScanEvery::Seconds30;

    bool operator==(const ScanOptions &other) const
    {
        return is_active == other.is_active && is_named_only == other.is_named_only
               && is_auto_refresh == other.is_auto_refresh && every == other.every;
    }
};

/* The clock may start again at 0, every 49 days. */
class ScanPlan {
public:
    void scan_in(uint32_t now_ms, uint32_t delay_ms);
    void cancel() { has_next_ = false; }

    bool has_next() const { return has_next_; }
    bool is_due(uint32_t now_ms) const;
    uint32_t seconds_left(uint32_t now_ms) const;       /* rounded up; 0: due, or none is planned */

private:
    bool has_next_ = false;
    uint32_t next_ms_ = 0;
};

}   // namespace ble_scan
