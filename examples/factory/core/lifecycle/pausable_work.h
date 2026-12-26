/**
 * @file  pausable_work.h
 * @brief Work of other threads that the UI thread can pause: the requests the web server answers, a scan for the
 *        desktop. Every piece of work asks first and says when it is done:
 *
 *   PausableWork::Run run(s_requests, shut_down_socket, &socket);
 *   if (!run) return;                          // paused: do not start
 *   while (read_some() && !run.is_broken_off()) ...
 *
 * The UI thread pauses it, with a limit:
 *
 *   if (!s_requests.pause({milliseconds(300), milliseconds(700)})) refuse();     // nothing is paused then
 *   ...
 *   s_requests.resume();
 *
 * A Run that was broken off stays so, also when the work was resumed meanwhile: it ends late, and the next pause
 * waits for it again. Whoever pauses must hold nothing a Run may need to end (lock_break.h).
 */
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>

class PausableWork {
public:
    struct Patience {
        std::chrono::milliseconds to_finish;        /* until the running work is broken off */
        std::chrono::milliseconds to_break_off;     /* from then on, until the pause is given up */
    };

    PausableWork() = default;
    PausableWork(const PausableWork &) = delete;
    PausableWork &operator=(const PausableWork &) = delete;

    /* No Run is granted from here on, and those that are running have ended when this returns true. false: one still
     * runs after both limits; the work is resumed then. Work that is paused stays paused. One thread pauses and
     * resumes. */
    bool pause(Patience patience);
    void resume();
    /* Any thread; it may change right after. Also true while a pause is still waiting. */
    bool is_paused();

    class Run {
    public:
        /* `break_off` makes whatever this Run waits for return at once. It is called at most once, on the thread that
         * pauses and with the lock of this block held: it must neither wait nor use this block. */
        Run(PausableWork &work, void (*break_off)(void *context), void *context);
        ~Run();
        Run(const Run &) = delete;
        Run &operator=(const Run &) = delete;

        explicit operator bool() const { return is_granted_; }
        bool is_broken_off() const { return is_broken_off_; }

    private:
        friend class PausableWork;

        PausableWork &work_;
        void (*const break_off_)(void *context);
        void *const context_;
        std::atomic<bool> is_broken_off_{false};
        Run *next_ = nullptr;
        const bool is_granted_;                     /* last: it adds this Run to the list */
    };

private:
    bool add(Run *run);
    void remove(const Run *run);
    void break_off_all();

    std::mutex mutex_;                              /* guards the fields below */
    std::condition_variable idle_;
    Run *running_ = nullptr;
    bool is_paused_ = false;
};
