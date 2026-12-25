/**
 * @file  low_memory_alarm.cpp
 * @brief Says once that the largest free block fell under a level (low_memory_alarm.h).
 */
#include "low_memory_alarm.h"

bool LowMemoryAlarm::falls_low(size_t largest)
{
    if (largest >= level_ + margin_) armed_ = true;
    if (!armed_ || largest >= level_) return false;
    armed_ = false;
    return true;
}
