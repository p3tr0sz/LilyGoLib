/**
 * @file  failure_log_opener.cpp
 * @brief Gives the tracker its failure log on internal flash (failure_log_opener.h).
 */
#include "failure_log_opener.h"

#include "hw_config.h"

#include <cerrno>
#include <new>
#include <string>
#include <sys/stat.h>

static bool open_log(MemoryTracker &tracker)
{
    const char *const root = hw_config_flash_root();
    if (!root) return false;
    try {
        const std::string folder = std::string(root) + "/log";
        if (mkdir(folder.c_str(), 0775) != 0 && errno != EEXIST) return false;
        tracker.keep_failures_in(folder + "/memory-failures");
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

void FailureLogOpener::poll(MemoryTracker &tracker, uint32_t now_ms)
{
    if (state_ == State::kOpen) return;
    if (state_ == State::kFailed && since_try_.elapsed(now_ms) < kRetryMs) return;
    since_try_.start(now_ms);
    state_ = open_log(tracker) ? State::kOpen : State::kFailed;
}
