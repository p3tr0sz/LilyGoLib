#include "background_work.h"

struct BackgroundWork::Shared final : BackgroundWork::StopSign {
    bool is_set() override
    {
        std::lock_guard<std::mutex> lock(mutex);
        return is_stopping;
    }

    bool wait_for(std::chrono::milliseconds time) override
    {
        std::unique_lock<std::mutex> lock(mutex);
        return changed.wait_for(lock, time, [this] { return is_stopping; });
    }

    void finish(State result)
    {
        std::lock_guard<std::mutex> lock(mutex);
        state = result;
        changed.notify_all();
    }

    std::mutex mutex;
    std::condition_variable changed;
    bool is_stopping = false;
    State state = State::Busy;
};

void BackgroundWork::run(const std::shared_ptr<Shared> &shared, const Work &work)
{
    bool succeeded = false;
    try {
        succeeded = work(*shared);
    } catch (...) {
        /* An exception must not leave the thread; it is a failure like any other. */
    }
    shared->finish(succeeded ? State::Done : State::Failed);
}

bool BackgroundWork::start(Work work)
{
    if (state() == State::Busy) return false;
    stop();                             /* one that has finished still has its thread */
    try {
        auto shared = std::make_shared<Shared>();
        thread_ = std::thread([shared, work = std::move(work)] { run(shared, work); });
        shared_ = std::move(shared);
    } catch (...) {
        return false;
    }
    return true;
}

bool BackgroundWork::stop()
{
    if (!thread_.joinable()) return true;
    const std::shared_ptr<Shared> shared = std::move(shared_);
    shared_ = nullptr;
    std::unique_lock<std::mutex> lock(shared->mutex);
    shared->is_stopping = true;
    shared->changed.notify_all();
    const bool has_ended = shared->changed.wait_for(lock, stop_limit_, [&] { return shared->state != State::Busy; });
    lock.unlock();
    if (has_ended) thread_.join();
    else thread_.detach();
    return has_ended;
}

BackgroundWork::State BackgroundWork::state() const
{
    if (!shared_) return State::Idle;
    std::lock_guard<std::mutex> lock(shared_->mutex);
    return shared_->state;
}
