#include "missed_alarms.h"

#include <algorithm>

bool MissedAlarms::add(size_t slot, LocalMinute at)
{
    if (entries_[slot].told == at) return false;
    entries_[slot].to_tell = at;
    return true;
}

void MissedAlarms::was_told_wrongly(Entry &entry)
{
    entry.told.reset();
    entry.has_untrue_notice = true;
}

void MissedAlarms::rang(size_t slot, LocalMinute at)
{
    Entry &entry = entries_[slot];
    if (entry.to_tell == at) entry.to_tell.reset();
    if (entry.told == at) was_told_wrongly(entry);
}

void MissedAlarms::clock_went_back(LocalMinute now)
{
    for (Entry &entry : entries_) {
        if (entry.to_tell > now) entry.to_tell.reset();
        if (entry.told > now) was_told_wrongly(entry);
    }
}

bool MissedAlarms::is_any() const
{
    return std::any_of(entries_.begin(), entries_.end(), [](const Entry &entry) { return entry.to_tell || entry.told; });
}

std::optional<MissedAlarms::Missed> MissedAlarms::to_tell() const
{
    std::optional<Missed> oldest;
    for (size_t slot = 0; slot < entries_.size(); slot++) {
        const std::optional<LocalMinute> &at = entries_[slot].to_tell;
        if (at && (!oldest || *at < oldest->at)) oldest = Missed{ slot, *at };
    }
    return oldest;
}

bool MissedAlarms::was_told(size_t slot, LocalMinute at)
{
    Entry &entry = entries_[slot];
    if (entry.to_tell != at) return false;
    entry.told = at;
    entry.to_tell.reset();
    return true;
}

std::optional<size_t> MissedAlarms::untrue_notice() const
{
    for (size_t slot = 0; slot < entries_.size(); slot++) {
        if (entries_[slot].has_untrue_notice) return slot;
    }
    return std::nullopt;
}
