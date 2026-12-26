/**
 * @file  pausable_work.cpp
 * @brief Work of other threads that the UI thread can pause (pausable_work.h).
 */
#include "pausable_work.h"

#include "core/time/steady_wait.h"

bool PausableWork::pause(Patience patience)
{
    std::unique_lock<std::mutex> lock(mutex_);
    is_paused_ = true;
    const auto is_idle = [this] { return running_ == nullptr; };
    if (steady_wait(idle_, lock, patience.to_finish, is_idle)) return true;
    break_off_all();
    if (steady_wait(idle_, lock, patience.to_break_off, is_idle)) return true;
    is_paused_ = false;
    return false;
}

void PausableWork::resume()
{
    std::lock_guard<std::mutex> lock(mutex_);
    is_paused_ = false;
}

bool PausableWork::is_paused()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return is_paused_;
}

void PausableWork::break_off_all()
{
    for (Run *run = running_; run; run = run->next_) {
        if (!run->is_broken_off_.exchange(true)) run->break_off_(run->context_);
    }
}

bool PausableWork::add(Run *run)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (is_paused_) return false;
    run->next_ = running_;
    running_ = run;
    return true;
}

void PausableWork::remove(const Run *run)
{
    std::lock_guard<std::mutex> lock(mutex_);
    Run **link = &running_;
    while (*link != run) link = &(*link)->next_;
    *link = run->next_;
    if (!running_) idle_.notify_all();
}

PausableWork::Run::Run(PausableWork &work, void (*break_off)(void *context), void *context)
    : work_(work), break_off_(break_off), context_(context), is_granted_(work.add(this))
{
}

PausableWork::Run::~Run()
{
    if (is_granted_) work_.remove(this);
}
