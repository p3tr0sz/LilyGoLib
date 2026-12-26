/**
 * @file  memory_tracker.h
 * @brief Watches internal RAM: puts the ring, ledger, history, alarm and failure log together.
 *
 * The probe, the clock and the listener come from outside, so a test can play a day in a moment. Everything
 * runs on the UI thread except failures().record(), which any task may call.
 */
#pragma once

#include "app_ram_observer.h"
#include "core/time/elapsed_time.h"
#include "failure_ring.h"
#include "low_memory_alarm.h"
#include "memory_snapshot.h"
#include "ram_history.h"
#include "ram_ledger.h"
#include "rotating_log.h"
#include "uptime.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/* What the tracker finds, as it happens. UI thread. */
class MemoryListener {
public:
    /* One line for the log about one failed allocation. */
    virtual void allocation_failed(const char *line) = 0;
    /* The largest block is under the level now. Called only when there is MemoryLimits::room_to_tell. true: the
     * person was told, once per fall. If this returns false or throws std::bad_alloc, nobody was, and it is
     * called again at a later check. */
    virtual bool memory_low(internal_ram_t now) = 0;

protected:
    ~MemoryListener() = default;
};

struct MemoryLimits {
    uint32_t settle_ms;           /* RamLedger's quiet time */
    size_t low_level;             /* LowMemoryAlarm's level and margin, for the largest block */
    size_t low_margin;
    size_t room_to_tell;          /* what the listener's memory_low() takes, of the kind LVGL takes */
};

class MemoryTracker final : public AppRamObserver {
public:
    using Probe = internal_ram_t (*)();

    MemoryTracker(Probe probe, MemoryListener &listener, const MemoryLimits &limits);

    FailureRing &failures() { return ring_; }

    /* Failures are also written to <base>.log from now on, so they survive a restart. */
    void keep_failures_in(const std::string &base);

    void app_opened(const char *app, internal_ram_t before) override;
    void app_refused() override;
    void app_closed() override;

    /* Every loop. */
    void poll(uint32_t now_ms);

    /* The closed app's change has been taken: opening one now is counted. */
    bool at_rest() const { return ledger_.at_rest(); }
    uint32_t settle_ms() const { return ledger_.settle_ms(); }
    void set_settle_ms(uint32_t settle_ms) { ledger_.set_settle_ms(settle_ms); }

    AppRamRow app_row(const char *app) const { return ledger_.row_of(app); }
    /* May throw std::bad_alloc. */
    MemorySnapshot snapshot() const;

private:
    /* Something due every so often. */
    class Interval {
    public:
        explicit Interval(uint32_t every_ms) : every_ms_(every_ms) {}
        bool due(uint32_t now_ms);

    private:
        uint32_t every_ms_;
        ElapsedTime since_last_;
        bool started_ = false;
    };

    void write_down_failures();
    void settle_failures();
    bool take_failure(MemoryFailure &failure);
    bool keep(const MemoryFailure &failure);
    void forget_oldest();
    void write_down_kept();
    size_t write_to_file(size_t count);
    void tell(const MemoryFailure &failure);
    void check_low_memory();

    Probe probe_;
    MemoryListener &listener_;
    Uptime uptime_;
    FailureRing ring_;
    RamLedger ledger_;
    RamHistory history_;
    LowMemoryAlarm alarm_;
    size_t room_to_tell_;
    std::unique_ptr<RotatingLog> log_;
    std::vector<MemoryFailure> recent_;
    size_t unwritten_ = 0;         /* the last ones of recent_: neither in the log nor in the file yet */
    uint32_t not_kept_ = 0;        /* failures taken from the ring that no list, log or file ever had */
    char open_app_[32] = "";
    uint32_t file_lines_left_ = 0;
    Interval drain_, check_, minute_;
};
