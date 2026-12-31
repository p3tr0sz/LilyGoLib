/**
 * @file  crash_log.h
 * @brief What the watch did before it crashed, as files: <flash>/crashes/ and the same on the card.
 *
 *   crashes.log, crashes-previous.log   a text for each crash, 32 KB together (core/memory/rotating_log.h)
 *   dump-0007.bin                       the stacks of all tasks, the last three; docs/crash-log.md says how to read one
 *
 * Nothing can be written to a file while the watch crashes. So the last steps are in memory that a restart leaves alone, the
 * system writes its core dump, and the next start makes the files of both. A dump holds pieces of memory: also messages and
 * passwords.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

/* One thing that has begun or ended, such as "backlight on"; the last 16 are kept, with their times. Rare ones only: one that comes
 * every second would push out the others. Up to 31 letters. UI thread, or the thread that restarts the watch. */
void crash_step(const char *what);

void crash_step_woken();        /* after light sleep, with what has woken the watch */

/* What the main loop does now, up to 15 letters. Only the last one is kept, so it may be said in each pass. UI thread. */
void crash_doing(const char *what);

struct CrashCircumstances {
    uint32_t free_internal_bytes;
    uint32_t largest_internal_bytes;
    int battery_percent;
    bool is_mesh_listening;
};
void crash_note_circumstances(const CrashCircumstances &now);      /* now and then. UI thread */

struct LastRestart {
    bool was_crash;
    std::string reason;         /* "PANIC", "BROWNOUT", ... */
    std::string app;            /* "": none was open */
    std::string now;            /* date and time of this start: nobody has noted that of the crash */
    std::vector<std::string> roots;     /* where the folder crashes/ goes: the flash, and the card if there is one */
};

/* Once, at the start. Writes nothing when there was no crash and no dump waits. */
void crash_log_save(const LastRestart &restart);
