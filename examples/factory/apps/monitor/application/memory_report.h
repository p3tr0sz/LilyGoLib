/**
 * @file  memory_report.h
 * @brief The memory snapshot as the JSON of GET /api/memory (docs/web-api.md, "Memory").
 */
#pragma once

#include "core/memory/memory_snapshot.h"

#include <cstddef>
#include <string>

/* What memory_report_json() takes at most, for memory_has_room_for(). */
constexpr size_t kMemoryReportRoom = 128 * 1024;

/* One app, as an object. */
std::string app_ram_json(const AppRamRow &app);

/* Apps with the most RAM that did not come back first. May throw std::bad_alloc. */
std::string memory_report_json(const MemorySnapshot &memory);
