/**
 * @file  crash_report.h
 * @brief One crash as the text that crashes.log gets.
 */
#pragma once

#include "crash_dump.h"
#include "crash_trail.h"

#include <optional>
#include <string>

std::string crash_report(const LastRestart &restart, const FormerTrail &trail, const std::optional<CrashSummary> &summary,
                         const std::string &dump_file);
