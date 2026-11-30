/**
 * @file  web_log_sd.h
 * @brief Persist the console log to the SD card (see web_log_sd.cpp).
 */
#pragma once

#include "web_internal.h"

#if FACTORY_WEB

#include <string>

/* Append text (already-formatted log lines, newline-terminated) to the SD log file when a card
 * is present, so the log survives a crash reboot — the RAM ring (web_tool_system.cpp,
 * GET /api/logs) is lost on reboot. On the first write each boot the previous session's file is
 * rotated aside (<sd>/log/previous.log) for post-crash reading, and the current file is rotated
 * again when it passes a size cap, so the log stays bounded. No-op without a card. Returns true
 * if the text was written. UI thread (the monitor tool's once-a-second and stop callbacks). */
bool web_log_sd_write(const std::string &text);

#endif
