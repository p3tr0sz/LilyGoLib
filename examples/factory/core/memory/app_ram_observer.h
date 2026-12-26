/**
 * @file  app_ram_observer.h
 * @brief Who wants to know that an app opened, was refused or closed, with the internal RAM there was before
 *        it took anything. core/lifecycle/ram_watch reports; the memory tracker listens.
 */
#pragma once

#include "memory_probe.h"

class AppRamObserver {
public:
    /* `app` is valid during the call only. */
    virtual void app_opened(const char *app, internal_ram_t before) = 0;
    /* The app opened last did not get its resources or its memory, and is not open. */
    virtual void app_refused() = 0;
    /* The app opened last has closed and given back what it is going to give back at once. */
    virtual void app_closed() = 0;

protected:
    ~AppRamObserver() = default;
};
