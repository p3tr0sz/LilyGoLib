/**
 * @file  crash_log_wiring.h
 * @brief Tells the crash log (services/crash_log) how the last run ended and how the watch is, for the case that it crashes.
 */
#pragma once

/* Once, after setupGui(), which finds out how the last run ended. Takes about a second after a crash, else nothing. */
void crash_log_start();
