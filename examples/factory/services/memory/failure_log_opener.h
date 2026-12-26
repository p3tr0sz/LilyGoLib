/**
 * @file  failure_log_opener.h
 * @brief Gives the tracker its failure log on internal flash, <flash>/log/memory-failures.log, as soon as that is
 *        possible: the volume may not be mounted yet, or there may be no memory for it just now.
 */
#pragma once

#include "core/memory/memory_tracker.h"
#include "core/time/elapsed_time.h"

#include <cstdint>

class FailureLogOpener {
public:
    /* Asking for the volume can try to mount it, which is too slow for every loop. */
    static constexpr uint32_t kRetryMs = 30 * 1000;

    /* Every loop. Does nothing once the log is open. */
    void poll(MemoryTracker &tracker, uint32_t now_ms);

private:
    enum class State { kNotTried, kFailed, kOpen };

    State state_ = State::kNotTried;
    ElapsedTime since_try_;
};
