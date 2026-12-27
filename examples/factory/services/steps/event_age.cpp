#include "event_age.h"

uint32_t event_age_s(uint64_t event_ticks, uint64_t now_ticks)
{
    constexpr uint64_t TICKS_A_SECOND = 64000;
    constexpr uint64_t ALL_TICKS = (uint64_t(1) << 40) - 1;
    constexpr uint64_t LONGEST_SLEEP_S = 30 * 24 * 60 * 60;

    const uint64_t age_s = ((now_ticks - event_ticks) & ALL_TICKS) / TICKS_A_SECOND;
    return age_s <= LONGEST_SLEEP_S ? static_cast<uint32_t>(age_s) : 0;
}
