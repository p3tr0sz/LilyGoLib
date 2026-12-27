/**
 * @file  clock_store.h
 * @brief What of the clock survives a restart: hal/ keeps it in settings.json. false: not written, and what was to be
 *        saved holds until the restart.
 */
#pragma once

#include "clock.h"
#include "local_time.h"

class AlarmStore {
public:
    virtual std::optional<Alarm> alarm(size_t slot) = 0;
    /* It rings in later minutes only. Nothing: not known, as in a file of older firmware. May be nonsense. */
    virtual std::optional<LocalMinute> counts_after(size_t slot) = 0;
    /* Both in one writing. No alarm: frees the slot. */
    virtual bool save_alarm(size_t slot, const std::optional<Alarm> &alarm, std::optional<LocalMinute> counts_after) = 0;

protected:
    ~AlarmStore() = default;
};

class RecentLengthStore {
public:
    virtual uint32_t recent_length_s(size_t index) = 0;
    virtual bool add_recent_length(uint32_t seconds) = 0;       /* to the front, without a double */

protected:
    ~RecentLengthStore() = default;
};
