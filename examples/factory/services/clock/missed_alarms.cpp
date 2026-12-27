#include "missed_alarms.h"

#include <algorithm>

bool MissedAlarms::add(size_t slot, LocalMinute at)
{
    std::optional<Entry> &entry = entries_[slot];
    if (entry && entry->at == at && entry->is_told) return false;
    entry = Entry{ at, false };
    return true;
}

void MissedAlarms::was_not_missed(size_t slot)
{
    if (entries_[slot]->is_told) has_untrue_notice_[slot] = true;
    entries_[slot].reset();
}

void MissedAlarms::rang(size_t slot, LocalMinute at)
{
    if (entries_[slot] && entries_[slot]->at == at) was_not_missed(slot);
}

void MissedAlarms::clock_went_back(LocalMinute now)
{
    for (size_t slot = 0; slot < entries_.size(); slot++) {
        if (entries_[slot] && entries_[slot]->at > now) was_not_missed(slot);
    }
}

bool MissedAlarms::is_any() const
{
    return std::any_of(entries_.begin(), entries_.end(), [](const auto &entry) { return entry.has_value(); });
}

bool MissedAlarms::is_to_tell(size_t slot) const
{
    return entries_[slot] && !entries_[slot]->is_told;
}

std::optional<MissedAlarms::Missed> MissedAlarms::to_tell() const
{
    std::optional<Missed> oldest;
    for (size_t slot = 0; slot < entries_.size(); slot++) {
        if (is_to_tell(slot) && (!oldest || entries_[slot]->at < oldest->at)) oldest = Missed{ slot, entries_[slot]->at };
    }
    return oldest;
}

void MissedAlarms::was_told(LocalMinute at)
{
    for (std::optional<Entry> &entry : entries_) {
        if (entry && entry->at == at) entry->is_told = true;
    }
}

std::optional<size_t> MissedAlarms::untrue_notice() const
{
    for (size_t slot = 0; slot < has_untrue_notice_.size(); slot++) {
        if (has_untrue_notice_[slot]) return slot;
    }
    return std::nullopt;
}
