/**
 * @file  station_keeper.cpp
 * @brief Puts the station back on its network when it drops off (station_keeper.h).
 */
#include "station_keeper.h"

bool station_keeper_poll(station_keeper_t *keeper, uint32_t now_ms)
{
    if (!keeper->should_be_on() || keeper->connected()) {
        keeper->down = false;
        keeper->tried = false;
        return false;
    }
    if (!keeper->down) {
        keeper->down = true;
        keeper->down_since_ms = now_ms;
        return false;
    }
    /* Unsigned differences: correct across the 49-day wrap of a millisecond clock. */
    if (!keeper->tried) {
        if (now_ms - keeper->down_since_ms < keeper->grace_ms) return false;
    } else if (now_ms - keeper->tried_ms < keeper->retry_ms) {
        return false;
    }
    keeper->tried = true;
    keeper->tried_ms = now_ms;
    keeper->join();
    return true;
}
