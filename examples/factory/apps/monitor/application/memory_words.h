/**
 * @file  memory_words.h
 * @brief What the memory page says: amounts, times and rows in plain, short words.
 *
 * The desktop says the same (web/apps/monitor/memory_words.js); tests/memory_page_cases.tsv holds both to it. May
 * throw std::bad_alloc.
 */
#pragma once

#include "core/memory/memory_snapshot.h"
#include "memory_graph.h"

#include <cstdint>
#include <string>

namespace memory_words {

constexpr const char *kFree = "free";
constexpr const char *kLargest = "in one piece";
constexpr const char *kBluetooth = "Bluetooth needs 20 KB in one piece";
constexpr const char *kGraphHelp = "The fast memory inside the chip, shared by Wi-Fi, Bluetooth and apps. "
                                   "Empty parts: the watch slept or was off.";
constexpr const char *kNoHistory = "Nothing recorded yet.";
constexpr const char *kFailures = "Requests without memory";
constexpr const char *kFailuresHelp = "A part of the watch asked for memory and got none. It often tries another "
                                      "way then, so this is not always a fault.";
constexpr const char *kNoFailures = "None since the watch started.";
constexpr const char *kApps = "Apps, after closing";
constexpr const char *kAppsHelp = "Free memory shortly after the app closed, compared with before it opened. The "
                                  "worst time counts; minus means less came back.";
constexpr const char *kNoApps = "No app opened since the watch started.";
constexpr const char *kBusy = "The watch is short of memory just now. Trying again.";

/* 312 B, 1.5 KB, 57 KB, 2.3 MB: never more than there is. */
std::string amount(uint32_t bytes);
/* -312 B, +1 KB, 0 B */
std::string change(int32_t bytes);
/* just now, 5 min ago, 3 h ago, 2 days ago */
std::string age(uint32_t seconds);
/* 6 h ago: the left edge of the graph */
std::string graph_start(const MemoryGraph &graph);
/* Lowest: 38 KB, 21 KB in one piece */
std::string lowest(const MemoryGraph &graph);

/* How long ago a failure was. Its own clock starts again after 49 days, so an older one looks younger. */
uint32_t failure_age_s(uint32_t uptime_s, uint32_t failure_uptime_ms);
/* 4 KB for wifi */
std::string failure_title(const MemoryFailure &failure);
/* BLE Scanner open, 3 min ago */
std::string failure_detail(const MemoryFailure &failure, uint32_t uptime_s);
/* 3 more were not recorded. "" for none. */
std::string not_recorded(uint32_t dropped);

/* The app's worst change in free; "-" before the first one is known. */
std::string app_change(const AppRamRow &app);
/* largest piece -1 KB, 3 opens: the piece only when it changed */
std::string app_detail(const AppRamRow &app);

}  // namespace memory_words
