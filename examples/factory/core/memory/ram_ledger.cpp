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

/* The app's row, made on first use; nullptr when there is no memory for it. */
AppRamRow *RamLedger::row(const char *app)
{
    AppRamRow fresh = {};
    snprintf(fresh.app, sizeof(fresh.app), "%s", app ? app : "");
    const auto found = std::find_if(rows_.begin(), rows_.end(),
                                    [&](const AppRamRow &r) { return strcmp(r.app, fresh.app) == 0; });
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
    AppRamRow &closed = rows_[current_];
    closed.last_free = change(before_.free, now.free);
    closed.last_largest = change(before_.largest, now.largest);
    if (closed.counted == 0) {
        closed.worst_free = closed.last_free;
        closed.worst_largest = closed.last_largest;
    }
    closed.worst_free = std::min(closed.worst_free, closed.last_free);
    closed.worst_largest = std::min(closed.worst_largest, closed.last_largest);
    closed.counted++;
}
