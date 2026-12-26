/**
 * @file  background_scans.cpp
 * @brief Scans in the background, and their pause (background_scans.h).
 */
#include "background_scans.h"

#include "services/board/board_lock.h"

namespace {

using std::chrono::milliseconds;

/* A scan takes seconds, so there is no point in waiting for one to finish. */
constexpr PausableWork::Patience PATIENCE = { milliseconds(0), milliseconds(500) };

PausableWork s_scans;

void nothing_to_wake(void *)
{
}

}  // namespace

BackgroundScan::BackgroundScan() : run_(s_scans, nothing_to_wake, nullptr)
{
}

bool background_scans_pause(void)
{
    const LockBreak unlocked(board_lock);
    return s_scans.pause(PATIENCE);
}

void background_scans_resume(void)
{
    s_scans.resume();
}

bool background_scans_are_paused(void)
{
    return s_scans.is_paused();
}
