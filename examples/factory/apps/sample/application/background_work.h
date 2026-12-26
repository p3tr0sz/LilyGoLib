/**
 * @file  background_work.h
 * @brief Work the sample app does on a thread of its own, so that the tests can close an app in the middle of work.
 *        Not a pattern for other apps.
 *
 * A std::thread has 2,048 bytes of stack on the watch, wait_for() jumps when the time of the watch is set, and stop()
 * waits on the UI thread, which keeps the board lock meanwhile. Apps get services/background_task/ for this; it does not
 * exist yet.
 *
 * The thread shares only `Shared` with the app, never the app itself, so one that does not stop in
 * time can be left behind: it touches nothing that is gone, and its result is dropped.
 */
#pragma once

#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

class BackgroundWork {
public:
    enum class State { Idle, Busy, Done, Failed };

    /* Handed to the work: it asks between two steps, or waits here instead of sleeping. */
    class StopSign {
    public:
        virtual bool is_set() = 0;
        virtual bool wait_for(std::chrono::milliseconds time) = 0;      /* true: stop now */

    protected:
        ~StopSign() = default;
    };

    /* false, or an exception: it failed. */
    typedef std::function<bool(StopSign &stop)> Work;

    explicit BackgroundWork(std::chrono::milliseconds stop_limit) : stop_limit_(stop_limit) {}
    ~BackgroundWork() { stop(); }
    BackgroundWork(const BackgroundWork &) = delete;
    BackgroundWork &operator=(const BackgroundWork &) = delete;

    /* false: it is busy already, or there is no memory for a thread. */
    bool start(Work work);

    /* Does nothing when nothing runs. false: the work did not stop in time and was left behind. */
    bool stop();

    State state() const;

private:
    struct Shared;
    static void run(const std::shared_ptr<Shared> &shared, const Work &work);

    const std::chrono::milliseconds stop_limit_;
    std::shared_ptr<Shared> shared_;
    std::thread thread_;
};
