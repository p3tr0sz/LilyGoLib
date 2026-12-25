/**
 * @file  memory.cpp
 * @brief Memory tracking of the running watch (memory.h).
 */
#include "memory.h"

#include "core/memory/memory_tracker.h"
#include "hw_config.h"
#include "memory_platform.h"

#include <cstdio>
#include <new>
#include <string>
#include <sys/stat.h>

namespace {

/* How long after an app closed its RAM is compared. The slowest things to come and go are the audio task, which
 * exits after 10 s without sound (lifecycle/platform/audio_worker.h, 16 KB), and Wi-Fi rejoining after a
 * pause, a few seconds. */
constexpr uint32_t kSettleMs = 15 * 1000;
/* Bluetooth is refused under this (BLE_MIN_LARGEST_INTERNAL in ble_guard.cpp). */
constexpr size_t kBluetoothNeeds = 20 * 1024;
constexpr size_t kRecoveredBy = 4 * 1024;

class Findings final : public MemoryListener {
public:
    void set(const memory_tracking::Callbacks &callbacks) { callbacks_ = callbacks; }

    void allocation_failed(const char *line) override
    {
        if (callbacks_.log) callbacks_.log(line);
    }

    void memory_low(internal_ram_t now) override
    {
        if (!callbacks_.memory_low) return;
        char text[128];
        snprintf(text, sizeof(text), "Bluetooth may not start: %u KB in one piece, it needs %u KB. "
                 "Restarting the watch frees memory.", (unsigned)(now.largest / 1024),
                 (unsigned)(kBluetoothNeeds / 1024));
        callbacks_.memory_low("Memory is low", text);
    }

private:
    memory_tracking::Callbacks callbacks_ = {};
};

/* Static, not made on first use: a failing malloc() on another task must never be what constructs it. In
 * internal RAM: its ring is written while PSRAM may be the thing that fails. */
Findings s_findings;
MemoryTracker s_tracker(internal_ram_now, s_findings, { kSettleMs, kBluetoothNeeds, kRecoveredBy });

/* The flash volume is mounted during setup(), after begin(). */
void open_failure_log()
{
    const char *const root = hw_config_flash_root();
    if (!root) return;
    const std::string folder = std::string(root) + "/log";
    mkdir(folder.c_str(), 0775);
    s_tracker.keep_failures_in(folder + "/memory-failures");
}

}  // namespace

namespace memory_tracking {

void begin(const Callbacks &callbacks)
{
    s_findings.set(callbacks);
    memory_platform_watch_failures(s_tracker.failures());
}

void poll(uint32_t now_ms)
{
    static bool log_opened = false;
    if (!log_opened) {
        log_opened = true;
        open_failure_log();
    }
    s_tracker.poll(now_ms);
}

AppRamObserver &app_observer()
{
    return s_tracker;
}

bool snapshot(MemorySnapshot &out)
{
    try {
        out = s_tracker.snapshot();
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

bool at_rest()
{
    return s_tracker.at_rest();
}

#ifndef ARDUINO
void sim_set_settle_ms(uint32_t settle_ms)
{
    s_tracker.set_settle_ms(settle_ms);
}
#endif

}  // namespace memory_tracking
