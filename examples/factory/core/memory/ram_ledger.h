/**
 * @file  ram_ledger.h
 * @brief What each app leaves of internal RAM: opens, refusals, failed allocations, and the change between
 *        before it opened and after it closed.
 *
 * Right after an app closes, parts it paused are still coming back (Wi-Fi rejoins, tasks end), so the change
 * is taken from a second sample once a quiet time has passed. Two cases say nothing about the app and are not
 * counted: another app opened before the quiet time was over, and an app that opened during the quiet time of
 * the one before (or of start-up), whose "before" was still moving.
 *
 *   ledger.opened("BLE Scanner", ram);  ledger.closed();
 *   if (ledger.settles_now(now_ms)) ledger.settled(internal_ram_now());    // every loop
 */
#pragma once

#include "core/time/elapsed_time.h"
#include "memory_probe.h"

#include <cstdint>
#include <vector>

struct AppRamRow {
    char app[32];
    uint32_t opens;
    uint32_t refusals;             /* its resources were busy, or its memory did not fit */
    uint32_t failures;             /* allocations that failed while it was open */
    uint32_t counted;              /* closes whose change counts; without any, the changes below are 0 */
    int32_t last_free, worst_free;           /* bytes; negative is RAM that did not come back */
    int32_t last_largest, worst_largest;     /* the same for the largest free block */
};

/* One more change that counts. */
void add_change(AppRamRow &row, int32_t free, int32_t largest);

class RamLedger {
public:
    explicit RamLedger(uint32_t settle_ms) : settle_ms_(settle_ms) {}

    void opened(const char *app, internal_ram_t before);
    void refused();
    void closed();
    /* An allocation failed while this app was open; "" (none) is not kept per app. */
    void failed(const char *app);

    /* True once per quiet time, when it is over: the caller samples and calls settled(). */
    bool settles_now(uint32_t now_ms);
    void settled(internal_ram_t now);
    /* Nothing is open and nothing is coming back: an app opened now is counted. */
    bool at_rest() const { return phase_ == Phase::kRest; }

    uint32_t settle_ms() const { return settle_ms_; }
    void set_settle_ms(uint32_t settle_ms) { settle_ms_ = settle_ms; }

    /* In the order the apps were first seen. */
    const std::vector<AppRamRow> &rows() const { return rows_; }
    /* One app's row; all 0 when it has none. */
    AppRamRow row_of(const char *app) const;

private:
    enum class Phase { kClosing, kSettling, kRest, kOpen };

    static constexpr size_t kNoRow = SIZE_MAX;

    AppRamRow *row(const char *app);

    std::vector<AppRamRow> rows_;
    uint32_t settle_ms_;
    ElapsedTime settling_;
    /* Start-up settles like a close: Wi-Fi is still joining when the first app can open. */
    Phase phase_ = Phase::kClosing;
    size_t current_ = kNoRow;      /* index in rows_ of the app opened last */
    internal_ram_t before_ = {};
    bool counts_ = false;          /* the change of the current open will be counted */
};
