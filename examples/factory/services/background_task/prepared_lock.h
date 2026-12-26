/**
 * @file  prepared_lock.h
 * @brief A mutex and a condition for objects that are used in a destructor or at the end of a task, where nobody can say
 *        any more that the memory has run out.
 *
 * On the watch each takes about 100 bytes of internal RAM. Those of std:: say nothing when there is none: the mutex has
 * random content then, and the condition ends the firmware. These throw std::bad_alloc where they are made. Made, they
 * can be locked and notified without memory; only a wait takes some, for as long as it lasts.
 */
#pragma once

#include <condition_variable>
#include <mutex>
#include <new>

#include <pthread.h>

/* A mutex made and destroyed right before the real thing, which takes as much. */
struct RoomForALock {
    RoomForALock()
    {
        pthread_mutex_t trial;
        if (pthread_mutex_init(&trial, nullptr)) throw std::bad_alloc();
        pthread_mutex_destroy(&trial);
    }
};

/* Both are used once: some libraries take the memory only then. */
class PreparedMutex : private RoomForALock, public std::mutex {
public:
    PreparedMutex()
    {
        lock();
        unlock();
    }
};

class PreparedCondition : private RoomForALock, public std::condition_variable {
public:
    PreparedCondition() { notify_all(); }
};
