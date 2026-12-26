/**
 * @file  steady_wait.h
 * @brief Waits for another thread, with a limit that stays the same when the watch sets its clock.
 *
 *   std::unique_lock<std::mutex> lock(mutex_);
 *   if (!steady_wait(ended_, lock, limit, [this] { return has_ended_; })) give_up();
 *
 * condition_variable::wait_for() with a condition does not do that: on the watch (libstdc++ 8) it counts in the time of
 * day. Set back by an hour during the wait, the limit comes an hour later; set forward, at once. Here only the few
 * microseconds in which one wait begins are left.
 */
#pragma once

#include <algorithm>
#include <chrono>
#include <mutex>

/* true: `is_done`, asked with the lock held, was true within the limit. It is asked at least once, and once more after
 * the limit. */
template <typename Condition, typename IsDone>
bool steady_wait(Condition &changed, std::unique_lock<std::mutex> &lock, std::chrono::milliseconds limit, IsDone is_done)
{
    using std::chrono::steady_clock;
    static_assert(steady_clock::is_steady, "setting the time of day would change how long a wait lasts");
    constexpr std::chrono::milliseconds LONGEST_SLEEP = std::chrono::hours(1);     /* any limit fits into the sum */
    const auto start = steady_clock::now();
    while (!is_done()) {
        const auto waited = std::chrono::duration_cast<std::chrono::milliseconds>(steady_clock::now() - start);
        if (waited >= limit) return false;
        changed.wait_for(lock, std::min(limit - waited, LONGEST_SLEEP));
    }
    return true;
}
