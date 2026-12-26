/**
 * @file  lock_break.h
 * @brief Gives a recursive lock back for a moment, however often it was taken, and takes it again just as often: the
 *        UI thread holds the board lock while LVGL runs, and must not hold it while it waits for a thread that needs it.
 *
 *   {
 *       const LockBreak unlocked(board_lock);
 *       wait_for_the_server();
 *   }                                          // held again, also when the wait threw
 *
 * Whoever gets the lock meanwhile sees everything it protects as it is at that moment, so nothing may be half changed.
 */
#pragma once

struct RecursiveLock {
    void (*take)(void);
    bool (*give)(void);         /* gives it back once; false: the calling thread does not hold it */
};

/* For a thread that may not hold the lock at all: then it changes nothing. */
class LockBreakIfHeld {
public:
    explicit LockBreakIfHeld(const RecursiveLock &lock);
    ~LockBreakIfHeld();
    LockBreakIfHeld(const LockBreakIfHeld &) = delete;
    LockBreakIfHeld &operator=(const LockBreakIfHeld &) = delete;

    bool was_held() const { return times_held_ > 0; }

private:
    const RecursiveLock &lock_;
    int times_held_ = 0;
};

class LockBreak {
public:
    /* The calling thread must hold the lock: anything else is a mistake in the program and ends it. */
    explicit LockBreak(const RecursiveLock &lock);

private:
    const LockBreakIfHeld break_;
};
