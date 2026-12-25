/**
 * @file  memory.h
 * @brief Memory tracking of the running watch: the one MemoryTracker, fed by the heap and the clock.
 *
 * begin() first thing in setup(), so failures during start-up are caught; poll() in every loop(). All of it on
 * the UI thread, except where noted. What to do with a finding is passed in: a service knows neither the log
 * nor the notifications.
 */
#pragma once

#include "core/memory/app_ram_observer.h"
#include "core/memory/memory_snapshot.h"

#include <cstdint>

namespace memory_tracking {

struct Callbacks {
    void (*log)(const char *line);                      /* a failed allocation */
    /* Tell the person, once per fall. false: not possible just now, so it is called again a little later. */
    bool (*memory_low)(const char *title, const char *text);
};

void begin(const Callbacks &callbacks);
void poll(uint32_t now_ms);

/* For lifecycle/ram_watch, which knows when apps open and close. */
AppRamObserver &app_observer();

/* false: no memory for the copy. */
bool snapshot(MemorySnapshot &out);

/* Everything closed apps give back has come back: an app opened now is counted. */
bool at_rest();

/* What is known of one app since the watch started. */
AppRamRow app_row(const char *app);

#ifndef ARDUINO
/* The simulator's memory is made up; these set it for a test. The buffers of an app are taken off `ram` when it
 * opens, and come back when it closes. */
void sim_set_ram(internal_ram_t ram);
/* Of PSRAM only this figure is made up. It holds for the buffers of apps and for memory_has_room_for(). */
void sim_set_largest_psram(size_t bytes);
/* How many buffers apps hold right now. */
int sim_app_blocks();
void sim_set_settle_ms(uint32_t settle_ms);
/* Any thread, as on the watch. */
void sim_fail_allocation(size_t size, uint32_t caps);
#endif

}  // namespace memory_tracking
