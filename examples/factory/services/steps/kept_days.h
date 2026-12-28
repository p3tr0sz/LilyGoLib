/**
 * @file  kept_days.h
 * @brief The days whose steps are kept: the last seven and one more.
 *
 * The first is today by the clock of the watch, then come the others, those the watch was at last before older ones. When
 * there is no room, one goes that is none of the last seven, the one the watch was at longest ago. The one more is for a
 * wrong date: none of the seven is lost by it. Several wrong dates in a row can cost an older day, three in rare cases today.
 * Steps walked on a wrong date ahead of today wait for that day and are in its count then: with a full week kept up to two
 * days ahead, with fewer days up to seven, and longer if the watch is not worn in between.
 */
#pragma once

#include "steps.h"

#include <array>
#include <cstddef>
#include <cstdint>

struct DayOfSteps {
    int32_t day;                /* since the beginning of 1970, by the date on the watch */
    uint32_t steps;
};

inline bool operator==(const DayOfSteps &a, const DayOfSteps &b) { return a.day == b.day && a.steps == b.steps; }

class KeptDays {
public:
    static constexpr size_t MOST = LastDays::COUNT + 1;

    const DayOfSteps *begin() const { return days_.data(); }
    const DayOfSteps *end() const { return days_.data() + count_; }
    const DayOfSteps *today() const { return count_ ? begin() : nullptr; }      /* nullptr: no date was known yet */
    const DayOfSteps *find(int32_t day) const;                                  /* nullptr: nobody counted then */
    LastDays last_days(int32_t today) const;

    /* A day that is left without a step stays if the clock just goes on from it. After any other jump it was a wrong date, or
     * comes back with 0 anyway: so a clock that passes several wrong dates takes no room. */
    void turn_to(int32_t day);
    /* For after turn_to(). Dropped when the day is not kept and none of the last seven. */
    void add_steps(int32_t day, uint32_t steps);
    /* As the last one, for what a file has. false: there is no room, or the day is there. */
    bool append(const DayOfSteps &day);

private:
    void make_room(int32_t today);
    void insert(size_t place, const DayOfSteps &day);
    void remove(size_t place);

    std::array<DayOfSteps, MOST> days_ = {};
    size_t count_ = 0;
};

bool operator==(const KeptDays &a, const KeptDays &b);
