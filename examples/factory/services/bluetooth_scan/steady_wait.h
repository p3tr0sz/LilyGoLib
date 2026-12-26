/**
 * @file  steady_wait.h
 * @brief Waits for a condition with a limit that a change of the watch's time does not move.
 *
 * condition_variable::wait_for() of the watch's compiler counts on the system clock, which jumps when the time is set.
 */
#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>

/* false: the limit passed first. */
template <typename Condition>
bool steady_wait(std::condition_variable &changed, std::unique_lock<std::mutex> &lock, std::chrono::milliseconds limit,
                 Condition condition)
{
    const auto give_up = std::chrono::steady_clock::now() + limit;
    while (!condition()) {
        if (std::chrono::steady_clock::now() >= give_up) return false;
        changed.wait_until(lock, give_up);
    }
    return true;
}
