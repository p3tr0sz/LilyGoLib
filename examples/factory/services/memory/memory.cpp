/**
 * @file  memory.cpp
 * @brief Memory tracking of the running watch (memory.h).
 */
#include "memory.h"

#include "core/memory/bluetooth_need.h"
#include "core/memory/memory_room.h"
#include "core/memory/memory_tracker.h"
#include "failure_log_opener.h"
#include "memory_platform.h"

#include <cstdio>
#include <new>

namespace {

/* How long after an app closed its RAM is compared. The slowest things to come and go are the audio task, which
 * exits after 10 s without sound (lifecycle/platform/audio_worker.h, 16 KB), and Wi-Fi rejoining after a
 * pause, a few seconds. */
constexpr uint32_t kSettleMs = 15 * 1000;
constexpr size_t kRecoveredBy = 4 * 1024;
/* The popup took 10.5 KB of LVGL's memory in the simulator, drawing included. The rest is for the strings and for
 * what a screen that wakes up draws besides. */
constexpr size_t kRoomToTell = 48 * 1024;
/* A copy of a full day, of every app and of the last failures. */
constexpr size_t kRoomToCopy = 32 * 1024;

class Findings final : public MemoryListener {
public:
    void set(const memory_tracking::Callbacks &callbacks) { callbacks_ = callbacks; }

    void allocation_failed(const char *line) override
    {
        if (callbacks_.log) callbacks_.log(line);
    }

    bool memory_low(internal_ram_t now) override
    {
        if (!callbacks_.memory_low) return true;
        char text[128];
        snprintf(text, sizeof(text), "Bluetooth may not start: %u KB in one piece, it needs %u KB. "
                 "Restarting the watch frees memory.", (unsigned)(now.largest / 1024),
                 (unsigned)(kBluetoothLargestBlock / 1024));
        return callbacks_.memory_low("Memory is low", text);
    }

private:
    memory_tracking::Callbacks callbacks_ = {};
};

/* Static, not made on first use: a failing malloc() on another task must never be what constructs it. In
 * internal RAM: its ring is written while PSRAM may be the thing that fails. */
Findings s_findings;
MemoryTracker s_tracker(internal_ram_now, s_findings, { kSettleMs, kBluetoothLargestBlock, kRecoveredBy,
                                                         kRoomToTell });

FailureLogOpener s_failure_log;      /* from poll(), not begin(): flash is mounted later in setup() */

}  // namespace

namespace memory_tracking {

void begin(const Callbacks &callbacks)
{
    s_findings.set(callbacks);
    memory_platform_watch_failures(s_tracker.failures());
}

void poll(uint32_t now_ms)
{
    s_failure_log.poll(s_tracker, now_ms);
    s_tracker.poll(now_ms);
}

AppRamObserver &app_observer()
{
    return s_tracker;
}

bool snapshot(MemorySnapshot &out)
{
    if (!memory_has_room_for(HeapToAsk::kAny, kRoomToCopy)) return false;
    try {
        out = s_tracker.snapshot();
        return true;
    } catch (const std::bad_alloc &) {
        return false;              /* another task was faster */
    }
}

bool at_rest()
{
    return s_tracker.at_rest();
}

AppRamRow app_row(const char *app)
{
    return s_tracker.app_row(app);
}

uint32_t settle_ms()
{
    return s_tracker.settle_ms();
}

void set_settle_ms(uint32_t settle_ms)
{
    s_tracker.set_settle_ms(settle_ms);
}

}  // namespace memory_tracking
