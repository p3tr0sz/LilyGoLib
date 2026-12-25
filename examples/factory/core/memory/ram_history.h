/**
 * @file  ram_history.h
 * @brief The last 24 hours of internal RAM, one sample a minute, lost on restart. 11.5 KB, taken in one piece
 *        by the first sample (PSRAM on the watch: every block this large goes there).
 */
#pragma once

#include "memory_probe.h"

#include <cstddef>
#include <cstdint>
#include <memory>

struct RamSample {
    uint32_t free;
    uint32_t largest;
};

class RamHistory {
public:
    static constexpr uint32_t kSampleEverySeconds = 60;
    static constexpr size_t kSamples = 24 * 60;

    /* Past kSamples the oldest is overwritten. Without memory for the samples this keeps nothing, and the
     * next add() tries again. */
    void add(internal_ram_t ram);

    size_t size() const { return size_; }
    /* i from 0 (oldest) to size() - 1 (newest). */
    RamSample at(size_t i) const { return samples_[(next_ + kSamples - size_ + i) % kSamples]; }

private:
    std::unique_ptr<RamSample[]> samples_;
    size_t next_ = 0;
    size_t size_ = 0;
};
