/**
 * @file  log_tail.h
 * @brief The last lines of the log as the Terminal's `logs` command shows them.
 */
#pragma once

#include "core/log/line_ring.h"

#include <string>

/* Adds the last `count` lines to `out`, oldest first, each with a newline; or a line that says why there are none. */
void append_log_tail(const LineRing &log, uint32_t count, std::string &out);
