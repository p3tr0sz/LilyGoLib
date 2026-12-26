/**
 * @file  host_test_gate.h
 * @brief Holds a thread of a host test at one place until the test opens it, so that nothing depends on how fast the
 *        computer is.
 */
#pragma once

#include <condition_variable>
#include <mutex>

class Gate {
public:
    void open()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        is_open_ = true;
        opened_.notify_all();
    }

    void wait()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        opened_.wait(lock, [this] { return is_open_; });
    }

private:
    std::mutex mutex_;
    std::condition_variable opened_;
    bool is_open_ = false;
};
