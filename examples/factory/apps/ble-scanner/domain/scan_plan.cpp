#include "scan_plan.h"

namespace ble_scanner {

uint32_t interval_ms(ScanEvery every)
{
    switch (every) {
    case ScanEvery::Seconds15: return 15000;
    case ScanEvery::Seconds60: return 60000;
    case ScanEvery::Seconds30: break;
    }
    return 30000;
}

void ScanPlan::scan_in(uint32_t now_ms, uint32_t delay_ms)
{
    has_next_ = true;
    next_ms_ = now_ms + delay_ms;
}

bool ScanPlan::is_due(uint32_t now_ms) const
{
    return has_next_ && static_cast<int32_t>(now_ms - next_ms_) >= 0;
}

uint32_t ScanPlan::seconds_left(uint32_t now_ms) const
{
    if (!has_next_ || is_due(now_ms)) return 0;
    return (next_ms_ - now_ms + 999) / 1000;
}

}   // namespace ble_scanner
