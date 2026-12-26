/**
 * @file  start_task_sim.cpp
 * @brief A thread (start_task.h). Its stack is larger than on the watch, so one that is too small there does not show.
 */
#ifndef ARDUINO

#include "services/background_task/start_task.h"

#include "core/lifecycle/refusal_switch.h"

#include <thread>

bool start_task(const char *name, size_t, void (*body)(void *argument), void *argument)
{
    if (refusal_switch_take(name)) return false;        /* POST /api/_dev/refuse, and the tests */
    try {
        std::thread(body, argument).detach();
    } catch (...) {
        return false;
    }
    return true;
}

#endif /* !ARDUINO */
