/**
 * @file  station_log.cpp
 * @brief Which Wi-Fi lines are worth logging (station_log.h).
 */
#include "station_log.h"

bool StationLog::tell_failure(size_t reason)
{
    if (reason >= told_.size() || told_[reason]) return false;
    told_[reason] = true;
    join_told_ = false;
    return true;
}

bool StationLog::tell_join()
{
    joins_++;
    const bool tell = !join_told_;
    join_told_ = true;
    return tell;
}

unsigned StationLog::back_on_the_network()
{
    const unsigned joins = joins_;
    start_over();
    return joins;
}

void StationLog::start_over()
{
    told_.reset();
    join_told_ = false;
    joins_ = 0;
}
