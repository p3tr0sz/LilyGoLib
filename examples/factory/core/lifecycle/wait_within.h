/**
 * @file  wait_within.h
 * @brief Waits for another thread, with a limit that stays the same when the watch sets its clock.
 *
 *   std::unique_lock<std::mutex> lock(mutex_);
 *   if (!wait_within(limit, ended_, lock, [this] { return has_ended_; })) give_up();
 *
 * condition_variable::wait_for() with a condition does not do that: on the watch (libstdc++ 8) it counts in the time of
 * day. Set back by an hour during the wait, the limit comes an hour later; set forward, at once. Here only the few
 * microseconds in which one wait begins are left.
 */
#pragma once

#include <chrono>
#include <mutex>

/* true: `is_done`, asked with the lock held, was true within the limit. */
template <typename Condition, typename IsDone>
bool wait_within(std::chrono::milliseconds limit, Condition &changed, std::unique_lock<std::mutex> &lock, IsDone is_done)
{
    using Clock = std::chrono::steady_clock;
    const auto end = Clock::now() + limit;
    while (!is_done()) {
        const auto left = end - Clock::now();
        if (left <= Clock::duration::zero()) return false;
        changed.wait_for(lock, left);
    }
    return true;
}
