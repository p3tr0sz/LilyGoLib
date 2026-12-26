/**
 * @file  shared_stop_limit.h
 * @brief One limit for all the tasks that a thread stops while this lives, however many they are. The shell has one while
 *        it destroys an app, as an app closes within 5 s. Public with background_task.h.
 */
#pragma once

#include <chrono>

class SharedStopLimit {
public:
    explicit SharedStopLimit(std::chrono::milliseconds limit);
    ~SharedStopLimit();                         /* on the same thread, the last one made first */
    SharedStopLimit(const SharedStopLimit &) = delete;
    SharedStopLimit &operator=(const SharedStopLimit &) = delete;

    /* How long this thread may still wait for a task with a limit of its `own`. */
    static std::chrono::milliseconds for_this_thread(std::chrono::milliseconds own);

private:
    const SharedStopLimit *const outer_;
    const std::chrono::steady_clock::time_point end_;       /* never after that of the outer one */
};
