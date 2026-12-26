/**
 * @file  board_lock.cpp
 * @brief The board lock in the simulator (board_lock.h): a real one, so that threads that wait for each other on the
 *        watch do so here too.
 */
#ifndef ARDUINO

#include "services/board/board_lock.h"

#include <assert.h>
#include <pthread.h>

namespace {

struct RecursiveMutex {
    pthread_mutex_t handle;

    RecursiveMutex()
    {
        pthread_mutexattr_t attributes;
        pthread_mutexattr_init(&attributes);
        pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&handle, &attributes);
        pthread_mutexattr_destroy(&attributes);
    }
};

RecursiveMutex s_mutex;

bool give_if_held(void)
{
    return pthread_mutex_unlock(&s_mutex.handle) == 0;      /* EPERM when another thread holds it, or nobody */
}

}  // namespace

const RecursiveLock board_lock = { board_lock_take, give_if_held };

void board_lock_create(void)
{
}

void board_lock_take(void)
{
    pthread_mutex_lock(&s_mutex.handle);
}

void board_lock_give(void)
{
    const bool was_held = give_if_held();
    assert(was_held && "the board lock was given back by a thread that does not hold it");
    (void)was_held;
}

#endif /* !ARDUINO */
