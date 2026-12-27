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
    bool is_to_tell(size_t slot) const;

    std::optional<Missed> to_tell() const;      /* the oldest */
    void was_told(LocalMinute at);              /* for all alarms of that minute, as they ring as one, too */

    std::optional<size_t> untrue_notice() const;                                    /* its slot */
    void was_taken_back(size_t slot) { has_untrue_notice_[slot] = false; }

private:
    struct Entry {
        LocalMinute at;
        bool is_told;
    };

    void was_not_missed(size_t slot);

    std::array<std::optional<Entry>, Alarms::SLOTS> entries_;
    std::array<bool, Alarms::SLOTS> has_untrue_notice_{};
};
