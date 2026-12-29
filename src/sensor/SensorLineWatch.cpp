/**
 * @file      SensorLineWatch.cpp
 * @brief     Decides when the queue of a sensor with a level signal line is read.
 */
#include "SensorLineWatch.h"

void SensorLineWatch::start()
{
    isStarted_ = true;
}

bool SensorLineWatch::isReadDue(bool hasSignal, bool isHigh, uint32_t nowMs)
{
    if (!isStarted_) return false;
    if (hasSignal || !isHigh) lineWasLow();
    if (hasSignal) return true;
    if (!isHigh) return false;
    if (!isWaiting_) waitFrom(nowMs);
    return nowMs - waitsSinceMs_ >= pauseMs_;
}

bool SensorLineWatch::isStuckAfterRead(bool isHigh, uint32_t nowMs)
{
    if (!isHigh) {
        lineWasLow();
        return false;
    }
    if (readsInVain_ > 0) pauseMs_ = pauseMs_ * 2 < LONGEST_PAUSE_MS ? pauseMs_ * 2 : LONGEST_PAUSE_MS;
    waitFrom(nowMs);
    return ++readsInVain_ == READS_UNTIL_STUCK;
}

void SensorLineWatch::lineWasLow()
{
    isWaiting_ = false;
    pauseMs_ = FIRST_PAUSE_MS;
    readsInVain_ = 0;
}

void SensorLineWatch::waitFrom(uint32_t nowMs)
{
    isWaiting_ = true;
    waitsSinceMs_ = nowMs;
}
