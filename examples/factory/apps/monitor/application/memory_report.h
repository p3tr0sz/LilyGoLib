/**
 * @file  memory_report.h
 * @brief The memory snapshot as the JSON of GET /api/memory (docs/web-api.md, "Memory").
 */
#pragma once

#include "core/memory/memory_snapshot.h"

#include <string>

/* Apps with the most RAM that did not come back first. May throw std::bad_alloc. */
std::string memory_report_json(const MemorySnapshot &memory);
