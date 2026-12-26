/**
 * @file  lock_break.cpp
 * @brief Gives a recursive lock back for a moment (lock_break.h).
 */
#include "lock_break.h"

#include <assert.h>

LockBreak::LockBreak(const RecursiveLock &lock) : lock_(lock)
{
    while (lock_.give()) times_held_++;
    assert(times_held_ > 0 && "only the thread that holds the lock can give it back");
}

LockBreak::~LockBreak()
{
    for (; times_held_ > 0; times_held_--) lock_.take();
}
