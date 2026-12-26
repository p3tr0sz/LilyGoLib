/**
 * @file  recallable_part.cpp
 * @brief A part that is open for a worker task and can be called back (recallable_part.h).
 */
#include "recallable_part.h"

#include "core/time/steady_wait.h"

void RecallablePart::opened()
{
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = State::Open;
}

void RecallablePart::call_back()
{
    std::lock_guard<std::mutex> lock(mutex_);
    call_back_locked();
}

bool RecallablePart::take_back(std::chrono::milliseconds limit)
{
    std::unique_lock<std::mutex> lock(mutex_);
    call_back_locked();
    return steady_wait(closed_, lock, limit, [this] { return state_ == State::Closed; });
}

bool RecallablePart::is_closed()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == State::Closed;
}

bool RecallablePart::begin_use()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::Open) return false;
    is_in_use_ = true;
    return true;
}

void RecallablePart::end_use()
{
    std::lock_guard<std::mutex> lock(mutex_);
    is_in_use_ = false;
    if (state_ == State::CalledBack) close_locked();
}

void RecallablePart::call_back_locked()
{
    if (state_ != State::Open) return;
    state_ = State::CalledBack;
    if (!is_in_use_) close_locked();
}

void RecallablePart::close_locked()
{
    close_();
    state_ = State::Closed;
    closed_.notify_all();
}
