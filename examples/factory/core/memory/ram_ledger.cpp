/**
 * @file  ram_ledger.cpp
 * @brief What each app leaves of internal RAM (ram_ledger.h).
 */
#include "ram_ledger.h"

#include "memory_room.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <new>

static int32_t change(size_t before, size_t after)
{
    return (int32_t)after - (int32_t)before;
}

static AppRamRow empty_row(const char *app)
{
    AppRamRow row = {};
    snprintf(row.app, sizeof(row.app), "%s", app ? app : "");
    return row;
}

/* By the name as a row has it: cut to its size. */
template <typename Rows> static auto find_row(Rows &rows, const AppRamRow &wanted)
{
    return std::find_if(rows.begin(), rows.end(), [&](const AppRamRow &r) { return strcmp(r.app, wanted.app) == 0; });
}

void add_change(AppRamRow &row, int32_t free, int32_t largest)
{
    row.last_free = free;
    row.last_largest = largest;
    row.worst_free = row.counted == 0 ? free : std::min(row.worst_free, free);
    row.worst_largest = row.counted == 0 ? largest : std::min(row.worst_largest, largest);
    row.counted++;
}

AppRamRow RamLedger::row_of(const char *app) const
{
    const AppRamRow empty = empty_row(app);
    const auto found = find_row(rows_, empty);
    return found != rows_.end() ? *found : empty;
}

/* The app's row, made on first use; nullptr when there is no memory for it. */
AppRamRow *RamLedger::row(const char *app)
{
    const AppRamRow fresh = empty_row(app);
    const auto found = find_row(rows_, fresh);
    if (found != rows_.end()) return &*found;
    /* Bookkeeping must not stop an app from opening. The list may double when it grows. */
    if (!memory_has_room_for(MemoryKind::kAny, 2 * (rows_.size() + 1) * sizeof(AppRamRow))) return nullptr;
    try {
        rows_.push_back(fresh);
    } catch (const std::bad_alloc &) {
        return nullptr;            /* another task was faster */
    }
    return &rows_.back();
}

void RamLedger::opened(const char *app, internal_ram_t before)
{
    AppRamRow *const opened = row(app);
    counts_ = opened && at_rest();
    phase_ = Phase::kOpen;
    before_ = before;
    current_ = opened ? (size_t)(opened - rows_.data()) : kNoRow;
    if (opened) opened->opens++;
}

void RamLedger::refused()
{
    if (phase_ != Phase::kOpen) return;
    if (current_ != kNoRow) rows_[current_].refusals++;
    counts_ = false;               /* what a refused app took and gave back is not a leak of the app */
    phase_ = Phase::kClosing;
}

void RamLedger::closed()
{
    if (phase_ == Phase::kOpen) phase_ = Phase::kClosing;
}

void RamLedger::failed(const char *app)
{
    if (!app || !app[0]) return;
    AppRamRow *const failing = row(app);
    if (failing) failing->failures++;
}

bool RamLedger::settles_now(uint32_t now_ms)
{
    if (phase_ == Phase::kClosing) {        /* closed() has no clock: the quiet time starts here */
        phase_ = Phase::kSettling;
        settling_.start(now_ms);
    }
    if (phase_ != Phase::kSettling || settling_.elapsed(now_ms) < settle_ms_) return false;
    phase_ = Phase::kRest;
    return counts_;
}

void RamLedger::settled(internal_ram_t now)
{
    if (!counts_) return;
    counts_ = false;
    add_change(rows_[current_], change(before_.free, now.free), change(before_.largest, now.largest));
}
