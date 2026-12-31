/**
 * @file  crash_log_sim.cpp
 * @brief The simulator ends when it crashes, and the computer keeps its own report.
 */
#ifndef ARDUINO

#include "../crash_log.h"

void crash_step(const char *) {}
void crash_step_woken() {}
void crash_doing(const char *) {}
void crash_note_circumstances(const CrashCircumstances &) {}
void crash_log_save(const LastRestart &) {}

#endif /* !ARDUINO */
