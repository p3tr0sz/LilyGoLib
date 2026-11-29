/**
 * @file  lifecycle_log.h
 * @brief One line of the app-lifecycle log: serial on the watch, stdout in the simulator, and the
 *        web desktop's log (GET /api/logs) on both when the web server is built in.
 *
 * Implemented per platform: lifecycle_platform_esp.cpp, lifecycle_platform_sim.cpp; the host
 * tests link a fake that keeps the lines.
 */
#pragma once

void lifecycle_log(const char *line);
