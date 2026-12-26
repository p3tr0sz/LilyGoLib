/**
 * @file  background_task.h
 * @brief Work beside the UI thread, on a task with a name and a stack of its own size, that can be stopped with a limit.
 *
 *   class FileTest final : public TaskWork {                       // application/
 *       bool run(StopSign &stop) override { while (write_block()) if (stop.is_set()) return false; return true; }
 *       ...
 *   };
 *
 *   BackgroundTask task_{ "sd_test", 4096, std::chrono::milliseconds(500) };      // a member of the app
 *
 *   auto test = std::make_shared<FileTest>(path);
 *   if (task_.start(test) != TaskStart::Started) say("Not enough memory.");
 *   ...
 *   if (task_.state() == TaskState::Done) show(test->speed());     // the timer comes and looks
 *
 * Closing the app destroys the task and with it stops the work. A task that is not back within its limit is left behind:
 * it goes on until it returns, keeps its TaskWork alive for that long, and nobody hears of its result. Therefore a
 * TaskWork owns everything it uses, and has no pointer or reference to the app, a widget or a declared buffer.
 */
#pragma once

#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>

/* Handed to the work: it asks between two steps, or waits here instead of sleeping. */
class StopSign {
public:
    virtual bool is_set() = 0;
    virtual bool wait_for(std::chrono::milliseconds time) = 0;      /* true: stop now */

protected:
    ~StopSign() = default;
};

/* It never waits for the UI thread, which may be waiting for it, and touches neither LVGL nor what belongs to that thread
 * while it has the board lock. On the watch it waits for something at least once in 5 s, or the watch restarts: the
 * watchdog looks whether the core of the background tasks is ever idle. */
class TaskWork {
public:
    virtual ~TaskWork() = default;                  /* on the task, when that is the last to have it */
    virtual bool run(StopSign &stop) = 0;           /* false, or an exception: it failed */
};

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
     * min_free_internal and min_largest_internal. */
    BackgroundTask(const char *name, size_t stack_bytes, std::chrono::milliseconds stop_limit);
    ~BackgroundTask() { stop(); }
    BackgroundTask(const BackgroundTask &) = delete;
    BackgroundTask &operator=(const BackgroundTask &) = delete;

    /* Anything but Started: nothing runs that did not run before. */
    TaskStart start(std::shared_ptr<TaskWork> work);

    /* Sets the stop sign and does not wait: state() says when the work has ended, and how. With several tasks first ask
     * all of them, then stop() each. */
    void ask_to_stop();

    /* Sets the stop sign and waits. Then the state is Idle, and a result is dropped. Does nothing when nothing runs.
     * Meanwhile it gives the board lock back, if the calling thread has it, as the work may need it to end.
     * false: the work did not end in time and is left behind. From within the work itself: false at once; it ends when
     * it returns, and its state stays. */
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
    mutable std::mutex mutex_;                      /* guards run_ */
    std::shared_ptr<Run> run_;                      /* shared with its task; nullptr: Idle */
};
