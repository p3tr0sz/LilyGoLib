/**
 * @file  missed_alarms.h
 * @brief The minutes in which a "Once" alarm did not ring, the last one of each alarm: which are to be told, which were
 *        told, and which notices are not true because the clock was wrong. Each alarm slot has one notice at most.
 */
#pragma once

#include "clock.h"
#include "local_time.h"

#include <array>

class MissedAlarms {
public:
    struct Missed {
        size_t slot;
        LocalMinute at;
    };

    bool add(size_t slot, LocalMinute at);      /* false: it was told already */
    void rang(size_t slot, LocalMinute at);     /* after all */
    void clock_went_back(LocalMinute now);      /* what is still to come was not missed */

    bool is_any() const;
    bool is_to_tell(size_t slot) const { return entries_[slot].to_tell.has_value(); }

    std::optional<Missed> to_tell() const;      /* the oldest */
    /* For each alarm: those of a minute are told together, as they ring as one, too. false: this one was not to tell. */
    bool was_told(size_t slot, LocalMinute at);

    std::optional<size_t> untrue_notice() const;                                    /* its slot */
    void was_taken_back(size_t slot) { entries_[slot].has_untrue_notice = false; }

private:
    struct Entry {
        std::optional<LocalMinute> to_tell;
        std::optional<LocalMinute> told;        /* what its notice says; stays while a newer one is to be told */
        bool has_untrue_notice = false;
    };

    static void was_told_wrongly(Entry &entry);

    std::array<Entry, Alarms::SLOTS> entries_;
};
