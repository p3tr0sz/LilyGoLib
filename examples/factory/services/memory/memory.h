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

/* For core/lifecycle/ram_watch, which knows when apps open and close. */
AppRamObserver &app_observer();

/* false: no memory for the copy. */
bool snapshot(MemorySnapshot &out);

/* Everything closed apps give back has come back: an app opened now is counted. */
bool at_rest();

/* What is known of one app since the watch started. */
AppRamRow app_row(const char *app);

/* How long after a close an app's change is taken: 15 s, unless a test sets another time. */
uint32_t settle_ms();
void set_settle_ms(uint32_t settle_ms);

#ifndef ARDUINO
/* The simulator's memory is made up; these set it for a test. What the shell holds for an open app is taken off it
 * and comes back when the app closes. */
void sim_set_ram(internal_ram_t ram);
/* Free PSRAM, and how much of it is in one piece (sim_psram.h). LVGL takes its memory off it as well, malloc() does not. */
void sim_set_psram(uint32_t free, uint32_t largest);
/* How many blocks the shell holds for the open app: its buffers, and the reserve for closing. */
int sim_app_blocks();
/* Any thread, as on the watch. */
void sim_fail_allocation(size_t size, uint32_t caps);
#endif

}  // namespace memory_tracking
