/**
 * @file  memory_tracker.cpp
 * @brief Watches internal RAM (memory_tracker.h).
 */
#include "memory_tracker.h"

#include "memory_room.h"

#include <cstdio>
#include <new>

static constexpr uint32_t kDrainEveryMs = 1000;
/* Finding the largest block walks the heap under its lock: often enough to notice, too rarely to be felt. */
static constexpr uint32_t kCheckEveryMs = 2000;
static constexpr size_t kRecentFailures = 16;
static constexpr size_t kLogFileBytes = 16 * 1024;
/* A caller that retries for ever must not wear out the flash; the log in RAM still gets every line. */
static constexpr uint32_t kFileLinesPerMinute = 16;
/* One failure: its line in the log and, with the buffers of an open file, on flash. */
static constexpr size_t kRoomToWriteDown = 8 * 1024;

static std::string failure_line(const MemoryFailure &f)
{
    char line[256];
    snprintf(line, sizeof(line),
             "alloc failed: %u bytes caps=0x%x in %s task='%s' app='%s' at %u ms free_internal=%u largest_internal=%u",
             (unsigned)f.allocation.size, (unsigned)f.allocation.caps, f.allocation.function, f.allocation.task,
             f.app, (unsigned)f.allocation.uptime_ms, (unsigned)f.ram.free, (unsigned)f.ram.largest);
    return line;
}

bool MemoryTracker::Interval::due(uint32_t now_ms)
{
    if (started_ && since_last_.elapsed(now_ms) < every_ms_) return false;
    started_ = true;
    since_last_.start(now_ms);
    return true;
}

MemoryTracker::MemoryTracker(Probe probe, MemoryListener &listener, const MemoryLimits &limits)
    : probe_(probe), listener_(listener), ledger_(limits.settle_ms), alarm_(limits.low_level, limits.low_margin),
      room_to_tell_(limits.room_to_tell), drain_(kDrainEveryMs), check_(kCheckEveryMs),
      minute_(RamHistory::kSampleEverySeconds * 1000)
{
}

void MemoryTracker::keep_failures_in(const std::string &base)
{
    log_ = std::make_unique<RotatingLog>(base, kLogFileBytes);
}

void MemoryTracker::app_opened(const char *app, internal_ram_t before)
{
    settle_failures();        /* those so far are not this app's */
    snprintf(open_app_, sizeof(open_app_), "%s", app ? app : "");
    ledger_.opened(open_app_, before);
}

void MemoryTracker::app_refused()
{
    settle_failures();        /* while the app still has its name on them */
    open_app_[0] = '\0';
    ledger_.refused();
}

void MemoryTracker::app_closed()
{
    settle_failures();
    open_app_[0] = '\0';
    ledger_.closed();
}

void MemoryTracker::poll(uint32_t now_ms)
{
    const uint32_t uptime_s = uptime_.seconds(now_ms);
    if (minute_.due(now_ms)) {
        history_.add(uptime_s, probe_());
        file_lines_left_ = kFileLinesPerMinute;
    }
    if (drain_.due(now_ms)) write_down_failures();
    if (ledger_.settles_now(now_ms)) ledger_.settled(probe_());
    if (check_.due(now_ms)) check_low_memory();
}

void MemoryTracker::check_low_memory()
{
    const internal_ram_t now = probe_();
    if (!alarm_.rings(now.largest)) return;
    /* Telling takes memory, just now when there is little: still ringing, so the next check tries again. */
    if (!memory_has_room_for(MemoryKind::kPsram, room_to_tell_)) return;
    try {
        if (listener_.memory_low(now)) alarm_.told();
    } catch (const std::bad_alloc &) {
        /* Another task was faster. */
    }
}

/* In both of these at most one ring's worth: writing them down can itself fail to allocate. */

/* While there is no room for that they wait in the ring, where they cost nothing. */
void MemoryTracker::write_down_failures()
{
    for (uint32_t i = 0; i < FailureRing::kSlots; i++) {
        if (!memory_has_room_for(MemoryKind::kAny, kRoomToWriteDown) || !take_failure()) return;
    }
}

/* The open app changes, and with it whose they are: none may wait. */
void MemoryTracker::settle_failures()
{
    for (uint32_t i = 0; i < FailureRing::kSlots && take_failure(); i++) {}
}

/* It is either written down or counted as dropped. false: there was none. */
bool MemoryTracker::take_failure()
{
    MemoryFailure failure = {};
    if (!ring_.take(failure.allocation)) return false;
    snprintf(failure.app, sizeof(failure.app), "%s", open_app_);
    failure.ram = probe_();
    ledger_.failed(failure.app);
    if (!keep(failure)) not_kept_++;
    return true;
}

/* false: there is no memory for it. */
bool MemoryTracker::keep(const MemoryFailure &failure)
{
    if (!memory_has_room_for(MemoryKind::kAny, kRoomToWriteDown)) return false;
    try {
        if (recent_.size() >= kRecentFailures) recent_.erase(recent_.begin());
        recent_.push_back(failure);
    } catch (const std::bad_alloc &) {
        return false;              /* another task was faster */
    }
    write_down(failure);
    return true;
}

void MemoryTracker::write_down(const MemoryFailure &failure)
{
    try {
        const std::string line = failure_line(failure);
        listener_.allocation_failed(line.c_str());
        if (log_ && file_lines_left_ > 0) {
            file_lines_left_--;
            log_->append(line);
        }
    } catch (const std::bad_alloc &) {
        /* Another task was faster. snapshot() has the failure. */
    }
}

MemorySnapshot MemoryTracker::snapshot() const
{
    MemorySnapshot out;
    out.uptime_s = uptime_.seconds();
    out.now = probe_();
    out.failures = recent_;
    out.dropped = ring_.dropped() + not_kept_;
    out.apps = ledger_.rows();
    out.history.reserve(history_.size());
    for (size_t i = 0; i < history_.size(); i++) out.history.push_back(history_.at(i));
    return out;
}
