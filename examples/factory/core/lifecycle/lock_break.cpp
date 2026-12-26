/**
 * @file  lock_break.cpp
 * @brief Gives a recursive lock back for a moment (lock_break.h).
 */
#include "lock_break.h"

#include <assert.h>

LockBreakIfHeld::LockBreakIfHeld(const RecursiveLock &lock) : lock_(lock)
{
    while (lock_.give()) times_held_++;
}

LockBreakIfHeld::~LockBreakIfHeld()
{
    for (; times_held_ > 0; times_held_--) lock_.take();
}

LockBreak::LockBreak(const RecursiveLock &lock) : break_(lock)
{
    assert(break_.was_held() && "only the thread that holds the lock can give it back");
}
