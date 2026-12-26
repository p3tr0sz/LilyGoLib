/**
 * @file  background_task.h
 * @brief Work beside the UI thread, on a task with a name and a stack of its own size, that can be stopped with a limit.
 *
 *   class FileTest final : public TaskWork {                       // application/
 *       bool run(StopSign &stop) override { while (write_block()) if (stop.is_set()) return false; return true; }
 *       std::atomic<int> percent{ 0 };                             // what the app reads while it runs
 *       ...
 *   };
 *
 *   BackgroundTask task_{ "sd_test", 4096, std::chrono::milliseconds(500) };      // a member of the app
 *
 *   test_ = make_work<FileTest>(path);
 *   switch (task_.start(test_)) {
 *   case TaskStart::Started:    break;
 *   case TaskStart::Busy:
 *   case TaskStart::LeftBehind: say("The last test still runs."); break;
 *   case TaskStart::NoMemory:   say("Not enough memory."); break;
 *   }
 *   ...
 *   if (task_.state() == TaskState::Done) show(test_->speed());    // the timer comes and looks
 *
 * Closing the app destroys the task and with it stops the work. A task that is not back within its limit is left behind:
 * it goes on until it returns, keeps its TaskWork alive for that long, and nobody hears of its result. Therefore a
 * TaskWork owns everything it uses, and has no pointer or reference to the app, a widget or a declared buffer. The radio
 * or the card that the app had for itself is already given back then, and another app may be using it.
 */
#pragma once

#include "prepared_lock.h"
#include "shared_stop_limit.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

/* Handed to the work: it asks between two steps, or waits here instead of sleeping. */
class StopSign {
public:
    virtual bool is_set() = 0;
    virtual bool wait_for(std::chrono::milliseconds time) = 0;      /* true: stop now */

protected:
    ~StopSign() = default;
};

/* Rules for the work:
 *   - It never waits for the UI thread, which may be waiting for it, and touches neither LVGL nor what belongs to that
 *     thread while it has the board lock.
 *   - It has the board lock for one short access at a time: whoever stops it must have it back first, whatever the limit.
 *   - What the app reads of it while the task is Busy is atomic or has a lock.
 *   - On the watch it waits for something at least once in 5 s, or the watch restarts: the watchdog looks whether the core
 *     of the background tasks is ever idle. */
class TaskWork {
public:
    virtual ~TaskWork() = default;                  /* on the task, when that is the last to have it */
    virtual bool run(StopSign &stop) = 0;           /* false, or an exception: it failed */
};

/* nullptr: no memory, which start() then answers. Without an exception, as that must not leave a callback of LVGL. */
template <typename Work, typename... Arguments> std::shared_ptr<Work> make_work(Arguments &&...arguments)
{
    try {
        return std::make_shared<Work>(std::forward<Arguments>(arguments)...);
    } catch (const std::bad_alloc &) {
        return nullptr;
    }
}

enum class TaskState { Idle, Busy, Done, Failed };

enum class TaskStart {
    Started,
    Busy,           /* it runs already */
    LeftBehind,     /* a task of this name that was left behind has not returned yet, for example of the app before */
    NoMemory,
};

/* Any task may call it. */
class BackgroundTask {
public:
    /* An app closes within 5 s, and it has more to do than this. A longer limit is cut to it. */
    static constexpr std::chrono::milliseconds LONGEST_STOP{ 4000 };

    /* `name`: up to 15 letters, kept for as long as the program runs. `stack_bytes`: internal RAM; an app declares it in
     * min_free_internal and min_largest_internal. Throws std::bad_alloc, as other members of an app that opens do. */
    BackgroundTask(const char *name, size_t stack_bytes, std::chrono::milliseconds stop_limit);
    ~BackgroundTask();                              /* stop() */
    BackgroundTask(const BackgroundTask &) = delete;
    BackgroundTask &operator=(const BackgroundTask &) = delete;

    /* Anything but Started: nothing runs that did not run before. nullptr is NoMemory. */
    TaskStart start(std::shared_ptr<TaskWork> work);

    /* Sets the stop sign and does not wait: state() says when the work has ended, and how. An app with several tasks asks
     * all of them in its destructor: they are stopped one after the other, with one SharedStopLimit for all. */
    void ask_to_stop();

    /* Sets the stop sign and waits. Then the state is Idle, and a result is dropped. Does nothing when nothing runs.
     * Meanwhile it gives the board lock back, if the calling thread has it, as the work may need it to end.
     * false: the work did not end in time and is left behind. From within the work itself: false at once; it ends when
     * it returns, and its state stays. The stack is free only some ms after the end, as the idle task frees it. */
    bool stop();

    TaskState state() const;
    std::chrono::milliseconds stop_limit() const { return stop_limit_; }

private:
    friend class RunsLeftBehind;
    struct Run;
    static void carry_out(void *run);
    std::shared_ptr<Run> current() const;
    bool forget(const std::shared_ptr<Run> &run);

    const char *const name_;
    const size_t stack_bytes_;
    const std::chrono::milliseconds stop_limit_;
    mutable PreparedMutex mutex_;                   /* guards run_ */
    std::shared_ptr<Run> run_;                      /* shared with its task; nullptr: Idle */
};
