/**
 * @file  low_memory_alarm.h
 * @brief Says once that the largest free block fell under a level. It speaks again only after the block has
 *        recovered by a margin, so a value wavering around the level is one alarm and not many.
 */
#pragma once

#include <cstddef>

class LowMemoryAlarm {
public:
    LowMemoryAlarm(size_t level, size_t margin) : level_(level), margin_(margin) {}

    /* True while there is an alarm to tell about: from the value that set it off until told(). */
    bool rings(size_t largest);
    /* The person knows: quiet until the block has recovered. */
    void told() { armed_ = false; }

private:
    size_t level_;
    size_t margin_;
    bool armed_ = true;
};
