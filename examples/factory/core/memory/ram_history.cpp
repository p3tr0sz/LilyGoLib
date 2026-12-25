/**
 * @file  ram_history.cpp
 * @brief The last 24 waking hours of internal RAM (ram_history.h).
 */
#include "ram_history.h"

#include <new>

void RamHistory::add(uint32_t at_s, internal_ram_t ram)
{
    if (!samples_) samples_.reset(new (std::nothrow) RamSample[kSamples]);
    if (!samples_) return;
    samples_[next_] = { at_s, (uint32_t)ram.free, (uint32_t)ram.largest };
    next_ = (next_ + 1) % kSamples;
    if (size_ < kSamples) size_++;
}
