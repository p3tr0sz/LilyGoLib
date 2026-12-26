/**
 * @file  recallable_part.h
 * @brief A part of the watch that is open for a worker task and can be called back at any moment, so that an
 *        app gets the microphone while the web desktop's recorder still has a file to finish.
 *
 * The worker touches the part only inside a Use, for one short access at a time:
 *
 *   for (;;) {
 *       int count;
 *       {
 *           RecallablePart::Use use(s_microphone);
 *           if (!use) break;                    // called back
 *           count = web_hw_mic_read(samples, wanted);
 *       }
 *       write(samples, count);                  // a slow card keeps nobody waiting
 *   }
 *   s_microphone.call_back();                   // the worker is done with it
 *
 * Whoever calls it back waits for a Use that is running, and for nothing else: not for a worker that has not
 * started, nor for the card. So the UI thread may wait here, whatever the worker needs from it later.
 */
#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>

class RecallablePart {
public:
    /* `close` switches the part off. It runs once per opened(), on the thread that calls the part back or, if a
     * Use was running, on the worker's at the end of that Use. It must not use this object. */
    explicit RecallablePart(void (*close)(void)) : close_(close) {}
    RecallablePart(const RecallablePart &) = delete;
    RecallablePart &operator=(const RecallablePart &) = delete;

    /* The part was just switched on for a worker. Only while is_closed(). */
    void opened();

    /* No Use is granted from here on, and the part closes as soon as none is running. Any thread. */
    void call_back();

    /* call_back(), then waits until the part is closed. false: a Use is still running after `limit`; the part
     * closes when that one ends. */
    bool take_back(std::chrono::milliseconds limit);

    bool is_closed();

    /* One access by the worker. Test it before touching the part: false once the part was called back. */
    class Use {
    public:
        explicit Use(RecallablePart &part) : part_(part), is_granted_(part.begin_use()) {}
        ~Use() { if (is_granted_) part_.end_use(); }
        Use(const Use &) = delete;
        Use &operator=(const Use &) = delete;
        explicit operator bool() const { return is_granted_; }

    private:
        RecallablePart &part_;
        const bool is_granted_;
    };

private:
    enum class State { Closed, Open, CalledBack };

    bool begin_use();
    void end_use();
    void call_back_locked();
    void close_locked();

    void (*const close_)(void);
    std::mutex mutex_;                   /* guards the fields below; held while the part is switched off */
    std::condition_variable closed_;
    State state_ = State::Closed;
    bool is_in_use_ = false;
};
