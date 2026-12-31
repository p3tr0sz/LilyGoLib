/**
 * @file  saved_crash.h
 * @brief Makes the files of a crash from what it has left.
 */
#pragma once

#include "crash_dump.h"
#include "crash_trail.h"

/* The last step of a run that ended while it saved a crash. */
constexpr char SAVING_STEP[] = "saving a crash";

/* A dump that ended the start before, while it was read, is thrown away: the watch would restart for good.
 * The dump is forgotten once it is in a file, or the next crash without one would be told with it. false: there was something to
 * write, and not all of it could be. */
bool save_crash(const LastRestart &restart, const FormerTrail &trail, CrashDump &dump);
